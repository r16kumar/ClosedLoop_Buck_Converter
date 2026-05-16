/**
 * @file      ClosedLoop_Buck_Converter.ino
 * @author    Rohit Kumar
 * @brief     12V to 5V Closed-Loop Buck Converter Firmware
 * @details   Implements a discrete Proportional-Integral (PI) control loop 
 *            to regulate output voltage. Uses a 1:2 resistor voltage divider 
 *            on GPIO 34 for voltage feedback. No external control libraries used.
 */

// --- Hardware Pin Definitions ---
#define PWM_PIN       18        // Connects to IR2110 HIN (Pin 10)
#define FB_PIN        34        // ADC input from voltage divider (Output -> 10k -> GPIO34 -> 10k -> GND)

// --- PWM Configuration ---
#define PWM_FREQ      50000     // 50 kHz switching frequency
#define PWM_RES       10        // 10-bit resolution (0 - 1023)
#define MAX_DUTY      600       // Hard clamp: ~58% max duty cycle for safety (Prevents 100% lock-on)

// --- Control Loop Parameters ---
const float TARGET_VOLTAGE = 5.00;   // Setpoint

// PI Tuning Constants (Start small to prevent oscillation)
const float Kp = 1.20;          // Proportional gain: Reacts to current error
const float Ki = 0.05;          // Integral gain: Corrects long-term drift

// Loop state variables
float integral_sum = 0.0;
float current_duty = 0.0;       // Keeps track of the active duty cycle

// Timing
unsigned long last_time = 0;
const int LOOP_DELAY_MS = 10;   // Control loop runs at 100 Hz

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n[INIT] Starting Closed-Loop Buck Converter...");

  // 1. Initialize Hardware PWM
  ledcAttach(PWM_PIN, PWM_FREQ, PWM_RES);
  ledcWrite(PWM_PIN, 0); // Ensure MOSFET is off on boot

  // 2. Initialize ADC for Feedback
  analogReadResolution(12);         // 12-bit ADC (0-4095)
  analogSetAttenuation(ADC_11db);   // Allows reading up to ~3.3V safely

  Serial.println("[INIT] Hardware configured. Waiting 2 seconds before engaging control loop...");
  delay(2000);
}

void loop() {
  unsigned long current_time = millis();

  // Execute the control loop at a fixed time interval (10ms)
  if (current_time - last_time >= LOOP_DELAY_MS) {
    last_time = current_time;

    // --- Step 1: Read Feedback (Sensors) ---
    // Take an average of 4 samples to smooth out electrical noise
    int adc_raw = 0;
    for(int i = 0; i < 4; i++) {
      adc_raw += analogRead(FB_PIN);
    }
    adc_raw /= 4;

    // Convert raw ADC value to actual output voltage
    // (ADC / 4095) * 3.3V gives pin voltage. Multiply by 2.0 because of the 10k/10k divider.
    float pin_voltage = ((float)adc_raw / 4095.0) * 3.3;
    float measured_voltage = pin_voltage * 2.0;

    // --- Step 2: Calculate Error ---
    float error = TARGET_VOLTAGE - measured_voltage;

    // --- Step 3: PI Control Math ---
    // Proportional term
    float p_term = Kp * error;

    // Integral term (Accumulates error over time)
    integral_sum += error;

    // Anti-Windup: Clamp the integral to prevent it from spiraling out of control
    // if the target cannot be reached (e.g., 12V supply is turned off)
    if (integral_sum > 50.0)  integral_sum = 50.0;
    if (integral_sum < -50.0) integral_sum = -50.0;
    
    float i_term = Ki * integral_sum;

    // Calculate the required adjustment to the duty cycle
    float adjustment = p_term + i_term;

    // Apply adjustment
    current_duty += adjustment;

    // --- Step 4: Safety Clamps ---
    // Never allow the duty cycle to drop below 0 or exceed our safe maximum
    if (current_duty < 0) current_duty = 0;
    if (current_duty > MAX_DUTY) current_duty = MAX_DUTY;

    // --- Step 5: Drive Hardware ---
    ledcWrite(PWM_PIN, (int)current_duty);

    // --- Step 6: Telemetry (Output to Serial Plotter) ---
    // Only print every 100ms so we don't overwhelm the serial port
    if (current_time % 100 < LOOP_DELAY_MS) {
      Serial.print("Target:"); Serial.print(TARGET_VOLTAGE); Serial.print(",");
      Serial.print("Output:"); Serial.print(measured_voltage); Serial.print(",");
      Serial.print("Duty:"); Serial.println((int)current_duty);
    }
  }
}