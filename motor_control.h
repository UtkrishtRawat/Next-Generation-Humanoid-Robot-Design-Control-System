// Motor control module interface (draft, see README for status).
// The implementation in motor_control.c targets an STM32H745 and has
// not been run on hardware. It can be compiled on a PC for a logic
// smoke test with:  gcc -DHOST_TEST -Wall -Wextra motor_control.c -lm
#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <stdint.h>

void motor_control_init(void);
void motor_control_update(void);  // call at 1 kHz
void motor_set_target(uint8_t motor_id, float target_degrees);
float motor_get_position(uint8_t motor_id);
float motor_get_velocity(uint8_t motor_id);
void motor_enable(uint8_t motor_id, uint8_t enable);
void motor_set_pid(uint8_t motor_id, float kp, float ki, float kd);
uint8_t motor_get_error(uint8_t motor_id);
void motor_clear_error(uint8_t motor_id);

#endif
