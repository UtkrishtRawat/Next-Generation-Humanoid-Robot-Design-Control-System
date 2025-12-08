// Motor Control Module - STM32H745
// Main motor driver implementation for humanoid robot
// Handles PID control, encoder feedback, and safety limits

#include "motor_control.h"
#include "stm32h745xx.h"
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
    float last_error;
    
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
        motors[i].last_error = 0;
        
        // Safety parameters
        motors[i].max_velocity = 180.0f;  // degrees/sec
        motors[i].max_current = 10.0f;    // Amps
        motors[i].temp_limit = 80.0f;     // Celsius
        motors[i].enabled = 1;
        motors[i].error_flag = 0;
    }
    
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
    
    // Set PWM frequency to 32 kHz (for low EMI)
    TIM1->PSC = 0;  // No prescaler
    TIM1->ARR = 2812;  // 480MHz / 2812 = 32 kHz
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
        float raw_velocity = (motors[i].current_position - motors[i].last_error) / DT;
        motors[i].current_velocity = 0.7f * motors[i].current_velocity + 0.3f * raw_velocity;
        motors[i].last_error = motors[i].current_position;
        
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
        
        // Saturation: limit PWM to ±4095
        int16_t pwm_command = (int16_t)(control_output);
        if (pwm_command > 4095) pwm_command = 4095;
        if (pwm_command < -4095) pwm_command = -4095;
        
        motor_pwm_set(i, pwm_command);
    }
}

// Set motor PWM value (±4095 = ±100%)
static void motor_pwm_set(uint8_t motor_id, int16_t pwm_value) {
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
    // ... handle motors 3-5 with TIM3 and TIM4
}

// Read encoder position in degrees
static float encoder_read_degrees(uint8_t motor_id) {
    uint16_t raw_count = TIM5->CNT;  // Simplified: only Motor 0
    float turns = (float)raw_count / (float)ENCODER_PPR;
    return turns * 360.0f;  // Convert to degrees
}

// Read motor current via ADC
static float get_motor_current(uint8_t motor_id) {
    // Start ADC conversion
    ADC1->CFGR &= ~ADC_CFGR_CONT;
    ADC1->CR |= ADC_CR_ADSTART;
    
    // Wait for conversion
    while (!(ADC1->ISR & ADC_ISR_EOC));
    
    uint16_t adc_raw = ADC1->DR;
    float voltage = (float)adc_raw * 3.3f / 4095.0f;  // 12-bit to voltage
    float current = voltage / 0.2f;  // Assuming 0.2V = 1A scaling
    
    return current;
}

// Read motor winding temperature
static float get_motor_temperature(uint8_t motor_id) {
    // Simplified: use NTC thermistor in motor
    // Read from dedicated ADC channel
    float temp = 25.0f;  // Placeholder
    return temp;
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
