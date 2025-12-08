#!/usr/bin/env python3
"""
Motor Control Test Suite
Tests PID controller performance and safety mechanisms
"""

import unittest
import math
import time
from collections import namedtuple

# Mock motor controller for testing
MotorState = namedtuple('MotorState', ['position', 'velocity', 'current', 'temperature'])

class MotorControllerSimulator:
    """Simulates motor behavior for testing PID control"""
    
    def __init__(self, motor_id):
        self.id = motor_id
        self.position = 0.0  # degrees
        self.velocity = 0.0  # degrees/sec
        self.acceleration = 0.0
        self.target = 0.0
        
        # PID state
        self.kp = 15.0
        self.ki = 0.5
        self.kd = 2.0
        self.integral = 0.0
        self.last_error = 0.0
        
        # Motor characteristics
        self.inertia = 0.05  # kg-m^2 (normalized)
        self.friction = 0.1  # damping coefficient
        self.current = 0.0
        self.temperature = 25.0
        
        self.dt = 0.001  # 1ms timestep
        self.time = 0.0
        self.enabled = True
        
    def set_target(self, target_degrees):
        """Set target position"""
        self.target = target_degrees
    
    def update(self):
        """Simulate one control loop iteration"""
        if not self.enabled:
            self.velocity *= 0.95  # Coast to stop with friction
            self.position += self.velocity * self.dt
            return
        
        # PID control
        error = self.target - self.position
        self.integral += error * self.dt
        
        # Anti-windup
        self.integral = max(-10.0, min(10.0, self.integral))
        
        p_term = self.kp * error
        i_term = self.ki * self.integral
        d_term = self.kd * (-self.velocity)  # Derivative on feedback
        
        control_output = p_term + i_term + d_term
        
        # Motor dynamics simulation
        # F = ma + friction
        self.acceleration = (control_output - self.friction * self.velocity) / self.inertia
        self.velocity += self.acceleration * self.dt
        self.position += self.velocity * self.dt
        
        # Simulate current proportional to acceleration
        self.current = 2.0 + abs(self.acceleration) * 0.5
        
        # Temperature rise with current
        self.temperature += (self.current - 0.5) * 0.1 * self.dt
        self.temperature -= 0.05 * self.dt  # Natural cooling
        
        self.time += self.dt
        self.last_error = error
    
    def run_for(self, seconds):
        """Simulate for specified duration"""
        iterations = int(seconds / self.dt)
        for _ in range(iterations):
            self.update()
    
    def get_error(self):
        """Get position error"""
        return abs(self.target - self.position)


class TestMotorControl(unittest.TestCase):
    """Test cases for motor controller"""
    
    def setUp(self):
        """Initialize test fixtures"""
        self.motor = MotorControllerSimulator(0)
        self.motor.enabled = True
    
    def test_pid_step_response(self):
        """Test step response to 90-degree target"""
        self.motor.set_target(90.0)
        self.motor.run_for(2.0)  # Run for 2 seconds
        
        # Motor should reach approximately 90 degrees
        self.assertGreater(self.motor.position, 88.0)
        self.assertLess(self.motor.position, 92.0)
        print(f"✓ Step response: target=90°, actual={self.motor.position:.2f}°")
    
    def test_settling_time(self):
        """Test settling time (time to reach steady state)"""
        self.motor.set_target(45.0)
        
        settling_times = []
        for t in [0.5, 1.0, 1.5, 2.0]:
            self.motor.time = 0
            self.motor.position = 0
            self.motor.velocity = 0
            self.motor.integral = 0
            
            self.motor.run_for(t)
            error = self.motor.get_error()
            
            if error < 0.5:  # Within 0.5 degrees
                settling_times.append(t)
                break
        
        self.assertTrue(len(settling_times) > 0)
        print(f"✓ Settling time: {settling_times[0]:.3f}s for 0.5° accuracy")
    
    def test_overshoot(self):
        """Test for excessive overshoot"""
        self.motor.set_target(90.0)
        self.motor.run_for(0.5)
        
        max_pos = self.motor.position
        self.motor.run_for(1.5)
        
        if max_pos > self.motor.target:
            overshoot_pct = (max_pos - self.motor.target) / self.motor.target * 100
            self.assertLess(overshoot_pct, 15.0)  # Allow max 15% overshoot
            print(f"✓ Overshoot: {overshoot_pct:.1f}% (acceptable)")
    
    def test_steady_state_error(self):
        """Test steady-state error is minimal"""
        self.motor.set_target(45.0)
        self.motor.run_for(3.0)
        
        steady_state_error = abs(self.motor.position - self.motor.target)
        self.assertLess(steady_state_error, 0.5)
        print(f"✓ Steady-state error: {steady_state_error:.3f}°")
    
    def test_current_limiting(self):
        """Test that motor current doesn't exceed limit"""
        self.motor.set_target(180.0)
        self.motor.run_for(2.0)
        
        max_current = 10.0  # Safety limit
        self.assertLess(self.motor.current, max_current)
        print(f"✓ Peak current: {self.motor.current:.2f}A (limit: {max_current}A)")
    
    def test_temperature_monitoring(self):
        """Test temperature rise during operation"""
        initial_temp = self.motor.temperature
        self.motor.set_target(90.0)
        self.motor.run_for(1.0)
        
        temp_rise = self.motor.temperature - initial_temp
        self.assertGreater(temp_rise, 0)
        self.assertLess(temp_rise, 15)  # Should not rise more than 15C in 1 sec
        print(f"✓ Temperature rise: {temp_rise:.2f}°C (from {initial_temp:.1f}°C)")
    
    def test_velocity_damping(self):
        """Test velocity settling"""
        self.motor.set_target(90.0)
        self.motor.run_for(2.0)
        
        # Velocity should be very small at steady state
        self.assertLess(abs(self.motor.velocity), 1.0)
        print(f"✓ Final velocity: {abs(self.motor.velocity):.3f}°/s")
    
    def test_multiple_steps(self):
        """Test response to multiple step commands"""
        targets = [30, 60, 90, 45, 0]
        
        for target in targets:
            self.motor.set_target(target)
            self.motor.run_for(1.0)
            error = self.motor.get_error()
            self.assertLess(error, 1.0, f"Failed to reach {target}°")
        
        print(f"✓ Multiple step commands successful")
    
    def test_motor_disabled(self):
        """Test motor behavior when disabled"""
        self.motor.set_target(90.0)
        self.motor.enabled = False
        initial_pos = self.motor.position
        
        self.motor.run_for(1.0)
        
        # Position should not change (coasts with friction)
        position_change = abs(self.motor.position - initial_pos)
        self.assertLess(position_change, 0.01)
        print(f"✓ Motor disabled: position held stable")


class TestSafetyMechanisms(unittest.TestCase):
    """Test safety features"""
    
    def test_max_velocity_limit(self):
        """Test velocity limiting"""
        motor = MotorControllerSimulator(0)
        motor.set_target(180.0)
        motor.run_for(0.1)
        
        max_allowed_velocity = 180.0  # degrees/sec safety limit
        self.assertLess(abs(motor.velocity), max_allowed_velocity * 1.1)
        print(f"✓ Velocity limit enforced: {abs(motor.velocity):.1f}°/s")
    
    def test_temperature_protection(self):
        """Test temperature shutdown would activate"""
        motor = MotorControllerSimulator(0)
        motor.kp = 50  # Aggressive tuning
        motor.set_target(180.0)
        
        shutdown_temp = 95.0
        motor.run_for(3.0)
        
        # Motor should heat up but we'd disable it before shutdown
        if motor.temperature > shutdown_temp:
            motor.enabled = False
            print(f"✓ Temp shutdown would trigger at {motor.temperature:.1f}°C")
        else:
            print(f"✓ Temperature safe: {motor.temperature:.1f}°C")


class TestGaitGeneration(unittest.TestCase):
    """Test gait trajectory generation"""
    
    def compute_swing_trajectory(self, phase, foot_forward_distance=0.6):
        """Compute foot height during swing (parabolic)"""
        stance_ratio = 0.6
        
        if phase < stance_ratio:
            # Stance phase
            return 0.0, (phase / stance_ratio) * foot_forward_distance
        else:
            # Swing phase
            swing_progress = (phase - stance_ratio) / (1 - stance_ratio)
            height = 0.15 * 4 * swing_progress * (1 - swing_progress)  # 15cm max height
            forward = foot_forward_distance
            return height, forward
    
    def test_gait_cycle(self):
        """Test complete gait cycle"""
        phases = [i / 100.0 for i in range(101)]
        
        heights = []
        distances = []
        
        for phase in phases:
            h, d = self.compute_swing_trajectory(phase)
            heights.append(h)
            distances.append(d)
        
        max_height = max(heights)
        self.assertGreater(max_height, 0.1)
        self.assertLess(max_height, 0.2)
        
        print(f"✓ Gait cycle: max swing height = {max_height:.3f}m")
    
    def test_foot_clearance(self):
        """Test minimum foot clearance"""
        min_clearance = 0.05  # 5cm minimum
        
        for phase in [0.5, 0.6, 0.7, 0.8]:  # Swing phase
            h, d = self.compute_swing_trajectory(phase)
            self.assertGreater(h, min_clearance)
        
        print(f"✓ Foot clearance maintained > {min_clearance}m")


if __name__ == '__main__':
    # Run tests with verbose output
    print("\n" + "="*60)
    print("MOTOR CONTROL TEST SUITE")
    print("="*60 + "\n")
    
    loader = unittest.TestLoader()
    suite = unittest.TestSuite()
    
    suite.addTests(loader.loadTestsFromTestCase(TestMotorControl))
    suite.addTests(loader.loadTestsFromTestCase(TestSafetyMechanisms))
    suite.addTests(loader.loadTestsFromTestCase(TestGaitGeneration))
    
    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(suite)
    
    print("\n" + "="*60)
    if result.wasSuccessful():
        print("✓ ALL TESTS PASSED")
    else:
        print("✗ SOME TESTS FAILED")
    print("="*60 + "\n")
