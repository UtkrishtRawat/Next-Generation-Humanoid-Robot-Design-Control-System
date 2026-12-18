// Motor Control Module - STM32H745 (draft, NOT tested on hardware)
//
// PID position control for up to 6 motors with encoder feedback and
// over-current / over-temperature cutoffs. This is early firmware
// sketch code: only motors 0-2 have PWM output wired up, only motor 0
// has an encoder read, temperature sensing is a placeholder, and the
// timer/ADC register setup has not been verified against a real board
// or clock configuration. Building for the STM32 needs the STM32H745
// CMSIS/HAL headers, startup code and a linker script, none of which
// are in this repo.
//
// For a PC smoke test of the control logic (simulated plant, no
// hardware):  gcc -DHOST_TEST -Wall -Wextra -std=c11 motor_control.c -lm -o motor_control_host

#include "motor_control.h"
#ifndef HOST_TEST
#include "stm32h745xx.h"  // CMSIS device header, not included in this repo
#else
#include <stdio.h>
#endif
#include <string.h>
#include <math.h>

#define NUM_MOTORS 6
#define ENCODER_PPR 2048  // Pulses per revolution
#define CONTROL_LOOP_FREQ 1000  // 1 kHz
#define DT (1.0f / CONTROL_LOOP_FREQ)  // Timestep 1ms

// Motor control state structure
typedef struct {
    uint8_t id;
    float target_position;      // degrees
    float current_position;     // degrees
    float current_velocity;     // degrees/second
    
    // PID parameters
    float kp, ki, kd;
    float integral_error;
    float last_position;  // previous encoder reading, for velocity
    
    // Safety limits
    float max_velocity;         // degrees/second
    float max_current;          // Amps
    float temp_limit;           // Celsius
    uint16_t encoder_count;
    
    // Status
    uint8_t enabled;
    uint8_t error_flag;
} MotorController;

static MotorController motors[NUM_MOTORS];

#ifdef HOST_TEST
// Simulated plant for the PC smoke test: position integrates the PWM
// command as a simple velocity source. Nothing like a real motor.
static float host_position[NUM_MOTORS];
static int16_t host_pwm[NUM_MOTORS];
#endif

// Function prototypes
static void motor_pwm_set(uint8_t motor_id, int16_t pwm_value);
static float encoder_read_degrees(uint8_t motor_id);
static float get_motor_current(uint8_t motor_id);
static float get_motor_temperature(uint8_t motor_id);

// Initialize motor control system
void motor_control_init(void) {
    // Initialize all motor structures
    for (int i = 0; i < NUM_MOTORS; i++) {
        motors[i].id = i;
        motors[i].target_position = 0;
        motors[i].current_position = 0;
        motors[i].current_velocity = 0;
        
        // Default PID tuning (adjust per motor)
        motors[i].kp = 15.0f;
        motors[i].ki = 0.5f;
        motors[i].kd = 2.0f;
        motors[i].integral_error = 0;
        motors[i].last_position = 0;
        
        // Safety parameters
        motors[i].max_velocity = 180.0f;  // degrees/sec
        motors[i].max_current = 10.0f;    // Amps
        motors[i].temp_limit = 80.0f;     // Celsius
        motors[i].enabled = 1;
        motors[i].error_flag = 0;
    }
    
#ifndef HOST_TEST
    // Configure PWM timers (TIM1, TIM3, TIM4 for motor drives)
    // TIM1: Motors 0-2 (shoulders, elbows)
    // TIM3: Motors 3-4 (hips)
    // TIM4: Motor 5 (knee)
    
    // Enable timer clocks
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    RCC->APB1LENR |= RCC_APB1LENR_TIM3EN;
    RCC->APB1LENR |= RCC_APB1LENR_TIM4EN;
    
    // Configure GPIO for PWM output
    // PA8, PA9, PA10 = TIM1 (CH1, CH2, CH3)
    GPIOA->MODER |= 0x2 << (8*2) | 0x2 << (9*2) | 0x2 << (10*2);  // Alternate function
    GPIOA->AFR[1] |= 0x111 << 0;  // AF1 for TIM1
    
    // ARR matches the +-4095 command range used below. At a 480 MHz
    // timer clock that is ~117 kHz; the actual timer clock depends on
    // the clock tree setup, which is not in this repo, so treat the
    // frequency as unverified.
    TIM1->PSC = 0;  // No prescaler
    TIM1->ARR = 4095;
    TIM1->CCMR1 = 0x6868;  // PWM mode 1
    TIM1->CCER = 0x111;  // Enable compare output
    TIM1->CR1 |= TIM_CR1_CEN;  // Enable timer
    
    // Similar setup for TIM3 and TIM4...
    
    // Configure encoder input (TIM5 for Motor 0)
    // PA0 = TIM5_CH1, PA1 = TIM5_CH2 (quadrature input)
    RCC->APB1LENR |= RCC_APB1LENR_TIM5EN;
    TIM5->CCMR1 = 0x101;  // Input capture mode
    TIM5->CCER = 0x33;  // Capture on both edges
    TIM5->SMCR = 0x3;  // Encoder mode 3 (both edges)
    TIM5->ARR = 0xFFFF;  // 16-bit counter
    TIM5->CR1 |= TIM_CR1_CEN;
    
    // Configure ADC for current sensing
    // PA3, PA4, PA5 for current feedback
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    ADC1->CFGR = 0x30000;  // 16-bit resolution
    ADC1->SQR1 = 0x200;  // 1 conversion
    ADC1->SQR3 = 0x3;  // Channel 3 (PA3)
#endif  // HOST_TEST
}

// Main control loop - called at 1kHz from scheduler
void motor_control_update(void) {
    float temp_sensor;
    float current;
    
    for (int i = 0; i < NUM_MOTORS; i++) {
        if (!motors[i].enabled) continue;
        
        // Read encoder position
        motors[i].current_position = encoder_read_degrees(i);
        
        // Calculate velocity (first-order filter)
        float raw_velocity = (motors[i].current_position - motors[i].last_position) / DT;
        motors[i].current_velocity = 0.7f * motors[i].current_velocity + 0.3f * raw_velocity;
        motors[i].last_position = motors[i].current_position;
        
        // Check safety limits
        current = get_motor_current(i);
        if (current > motors[i].max_current) {
            motors[i].error_flag |= 0x01;  // Over-current flag
            motor_pwm_set(i, 0);
            continue;
        }
        
        temp_sensor = get_motor_temperature(i);
        if (temp_sensor > motors[i].temp_limit) {
            motors[i].error_flag |= 0x02;  // Over-temperature flag
            motor_pwm_set(i, 0);
            continue;
        }
        
        // PID calculation
        float error = motors[i].target_position - motors[i].current_position;
        
        // Anti-windup: limit integral term
        motors[i].integral_error += error * DT;
        if (motors[i].integral_error > 10.0f) motors[i].integral_error = 10.0f;
        if (motors[i].integral_error < -10.0f) motors[i].integral_error = -10.0f;
        
        // PID output (proportional + integral + derivative on feedback)
        float p_term = motors[i].kp * error;
        float i_term = motors[i].ki * motors[i].integral_error;
        float d_term = motors[i].kd * (-motors[i].current_velocity);
        
        float control_output = p_term + i_term + d_term;

        // Velocity limit: don't drive harder in the direction the
        // joint is already moving too fast.
        if ((motors[i].current_velocity > motors[i].max_velocity && control_output > 0) ||
            (motors[i].current_velocity < -motors[i].max_velocity && control_output < 0)) {
            control_output = 0;
        }

        // Saturation: limit PWM to ±4095 (clamp as float first, so a
        // large error can't overflow the int16 cast)
        if (control_output > 4095.0f) control_output = 4095.0f;
        if (control_output < -4095.0f) control_output = -4095.0f;
        int16_t pwm_command = (int16_t)(control_output);
        
        motor_pwm_set(i, pwm_command);
    }
}

// Set motor PWM value (±4095 = ±100%)
static void motor_pwm_set(uint8_t motor_id, int16_t pwm_value) {
#ifdef HOST_TEST
    if (motor_id < NUM_MOTORS) host_pwm[motor_id] = pwm_value;
    return;
#else
    uint16_t abs_pwm = (uint16_t)((pwm_value > 0) ? pwm_value : -pwm_value);
    uint8_t direction = (pwm_value > 0) ? 1 : 0;
    
    // Set direction GPIO
    if (motor_id == 0) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, direction ? GPIO_PIN_SET : GPIO_PIN_RESET);
        TIM1->CCR1 = abs_pwm;
    } else if (motor_id == 1) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, direction ? GPIO_PIN_SET : GPIO_PIN_RESET);
        TIM1->CCR2 = abs_pwm;
    } else if (motor_id == 2) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, direction ? GPIO_PIN_SET : GPIO_PIN_RESET);
        TIM1->CCR3 = abs_pwm;
    }
    // TODO: motors 3-5 (TIM3/TIM4) are not implemented yet, so those
    // motors currently get no PWM output at all.
#endif
}

// Read encoder position in degrees
static float encoder_read_degrees(uint8_t motor_id) {
#ifdef HOST_TEST
    // Advance the simulated plant one step: velocity ~ PWM command.
    if (motor_id >= NUM_MOTORS) return 0.0f;
    host_position[motor_id] += (float)host_pwm[motor_id] * 0.1f * DT;
    return host_position[motor_id];
#else
    (void)motor_id;  // TODO: only motor 0's encoder (TIM5) is read;
                     // every motor currently reports motor 0's position.
    // Note: TIM5->CNT is a raw wrapping count, so this also needs
    // multi-turn unwrapping before it means anything for a joint
    // that rotates past one revolution.
    uint16_t raw_count = TIM5->CNT;
    float turns = (float)raw_count / (float)ENCODER_PPR;
    return turns * 360.0f;  // Convert to degrees
#endif
}

// Read motor current via ADC
static float get_motor_current(uint8_t motor_id) {
#ifdef HOST_TEST
    if (motor_id >= NUM_MOTORS) return 0.0f;
    return fabsf((float)host_pwm[motor_id]) / 4095.0f * 8.0f;  // fake, amps
#else
    (void)motor_id;  // TODO: always reads the same ADC channel
    // Start ADC conversion
    ADC1->CFGR &= ~ADC_CFGR_CONT;
    ADC1->CR |= ADC_CR_ADSTART;
    
    // Wait for conversion
    while (!(ADC1->ISR & ADC_ISR_EOC));
    
    uint16_t adc_raw = ADC1->DR;
    float voltage = (float)adc_raw * 3.3f / 4095.0f;  // 12-bit to voltage
    float current = voltage / 0.2f;  // Assuming 0.2V = 1A scaling

    return current;
#endif
}

// Read motor winding temperature
static float get_motor_temperature(uint8_t motor_id) {
    (void)motor_id;
    // TODO: placeholder. No thermistor is actually read yet, so the
    // over-temperature cutoff above can never trigger on hardware.
    return 25.0f;
}

// Set target position for a motor (in degrees)
void motor_set_target(uint8_t motor_id, float target_degrees) {
    if (motor_id >= NUM_MOTORS) return;
    motors[motor_id].target_position = target_degrees;
}

// Get current position feedback
float motor_get_position(uint8_t motor_id) {
    if (motor_id >= NUM_MOTORS) return 0.0f;
    return motors[motor_id].current_position;
}

// Get current velocity
float motor_get_velocity(uint8_t motor_id) {
    if (motor_id >= NUM_MOTORS) return 0.0f;
    return motors[motor_id].current_velocity;
}

// Enable/disable motor (safety)
void motor_enable(uint8_t motor_id, uint8_t enable) {
    if (motor_id >= NUM_MOTORS) return;
    motors[motor_id].enabled = enable;
    if (!enable) {
        motor_pwm_set(motor_id, 0);
    }
}

// Tune PID parameters at runtime
void motor_set_pid(uint8_t motor_id, float kp, float ki, float kd) {
    if (motor_id >= NUM_MOTORS) return;
    motors[motor_id].kp = kp;
    motors[motor_id].ki = ki;
    motors[motor_id].kd = kd;
}

// Check for motor errors
uint8_t motor_get_error(uint8_t motor_id) {
    if (motor_id >= NUM_MOTORS) return 0xFF;
    return motors[motor_id].error_flag;
}

// Clear error flags
void motor_clear_error(uint8_t motor_id) {
    if (motor_id >= NUM_MOTORS) return;
    motors[motor_id].error_flag = 0;
}

#ifdef HOST_TEST
// PC smoke test: drive motor 0 to 90 degrees in the simulated plant
// and check it gets there without tripping a safety flag.
int main(void) {
    motor_control_init();
    motor_set_target(0, 90.0f);
    for (int step = 0; step < 5000; step++) {  // 5 s at 1 kHz
        motor_control_update();
    }
    float position = motor_get_position(0);
    float velocity = motor_get_velocity(0);
    uint8_t error = motor_get_error(0);
    printf("target=90.00 deg  position=%.2f deg  velocity=%.2f deg/s  error_flag=0x%02x\n",
           position, velocity, error);
    if (fabsf(position - 90.0f) > 2.0f || error != 0) {
        printf("HOST TEST FAILED\n");
        return 1;
    }
    printf("HOST TEST PASSED (simulated plant only, no hardware involved)\n");
    return 0;
}
#endif
