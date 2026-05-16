# 12V to 5V Closed-Loop Digital Buck Converter

**Author:** Rohit Kumar  
**Domain:** Power Electronics & Embedded Control Systems  

An open-source hardware and firmware implementation of a discrete-time, closed-loop DC-DC buck converter. This project demonstrates the step-down conversion of a 12V DC input to a highly regulated 5.0V DC output using an ESP32 microcontroller to execute a custom Proportional-Integral (PI) control loop.

## Hardware Demonstration
*(Click the image below to view the hardware test, soft-start sequence, and dynamic PI regulation)*

[![Closed-Loop Buck Converter Demo](https://img.youtube.com/vi/CUKh-f7CeCo/maxresdefault.jpg)](https://www.youtube.com/watch?v=CUKh-f7CeCo)

## Abstract & System Overview
Traditional switch-mode power supplies often rely on dedicated analog ICs. This project replaces the analog controller with a digital embedded system. The ESP32 generates a 50 kHz PWM signal to drive a high-side N-channel MOSFET via a bootstrap gate driver circuit. To maintain a constant 5V output under varying loads, the system continuously samples the output voltage and adjusts the PWM duty cycle in real-time (100 Hz control loop) using custom-written PI control algorithms, avoiding the use of black-box PID libraries.

## 1. Hardware Architecture
The power stage is designed around a classic buck topology, modified for high-side digital switching.

* **Microcontroller:** ESP32 (Utilizing 10-bit hardware PWM)
* **Gate Driver:** IR2110 with a custom bootstrap circuit (1N5819 diode, 100nF capacitor) to achieve full gate saturation for the high-side switch.
* **Power Switch:** IRFZ44N N-Channel MOSFET
* **Freewheeling Diode:** SR5100 (100V, 5A Schottky) for Continuous Conduction Mode (CCM).
* **LC Filter:** 330µH Inductor and 470µF Output Capacitor.
* **Feedback Network:** A 1:2 precision resistor voltage divider (10k / 10k) steps the 5V output down to a safe 2.5V for the ESP32's ADC (GPIO 34).

## 2. Control System & Signal Processing
The closed-loop regulation is entirely software-defined in C/C++.

* **Discrete PI Controller:** Computes the error between the measured voltage and the 5.0V target, applying Proportional (Kp = 1.20) and Integral (Ki = 0.05) gains to calculate the necessary duty cycle adjustment.
* **Oversampling Filter:** To mitigate switching noise coupling into the ADC, the firmware takes 4 consecutive ADC samples per cycle and applies a moving average filter before feeding the data into the PI loop.
* **Loop Timing:** The control math executes at a strict 10ms interval (100 Hz) to ensure deterministic behavior.

## 3. Firmware Safety Implementations
Directly controlling power electronics via software introduces unique hazards. The following safety protocols are hard-coded into the firmware:

1.  **Software Soft-Start:** The duty cycle initializes at 0% and gently ramps up, preventing massive inrush currents from saturating the inductor or damaging the output capacitor on boot.
2.  **Integral Anti-Windup:** If the 12V source is disconnected, the voltage error remains high. The integral sum is strictly clamped (+/- 50.0) to prevent mathematical windup and a subsequent 100% duty cycle spike upon reconnection.
3.  **Maximum Duty Cycle Clamp:** The firmware hard-clamps the PWM output to a maximum of 58%. Because bootstrap circuits physically cannot operate at 100% duty cycle (the bootstrap capacitor requires an "OFF" state to recharge), this prevents thermal runaway and catastrophic MOSFET failure.
