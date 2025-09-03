/*
  =====================================================================
  CONTROLLER TEMPLATE for Sensoric Shi-3-ld
  =====================================================================
  What this sketch does
  ---------------------
  * Runs a 100 ms (10 Hz) control loop driven by a hardware timer.
  * Reads and filters temperature from the analog sensor.
  * Calls a controller (students must place their own function).
  * Drives the heater using PWM (0..255).
  * Allows changing the reference temperature via the Serial Monitor.

  How to use
  ----------
  1) Fill in the TODOs (pins, controller call, etc.).
  2) Open Serial Monitor at 115200 baud. To change the reference, type a
     number (°C) and press Enter.

  Notes
  -----
  * Don't touch the timer block
  * The two silent numbers printed before telemetry (24 and 40) can be used
    as plot limits in your host app — keep or remove as you wish.
  =====================================================================
*/

#include <math.h>

/* --- TODO 1 --- */
/* --- PINOUT (adjust to your board) --------------------------------- */
// For WROOM 2 use 48; for WROOM 1 use 37
//#define heat 48          // ← uncomment for WROOM 2
#define heat 37            // ← default: WROOM 1
#define temp 4             // temperature sensor pin (do not change)

/* --- LOOP TIMING ------------------------------------------- */
// Ts = 0.1 s (100 ms) by default, matching identification template
volatile bool flag = true;  // set in ISR when a control step should execute
hw_timer_t *Timer0 = NULL;  // do not change ISR contents
void IRAM_ATTR Timer0_ISR() { flag = true; }

/* --- TODO 2 --- */
/* --- CONTROLLER INPUT PARAMETERS X, U ------------------------------ */
double x[/* put the proper length here */] = { /* put your values here */ };
double u[/* put the proper length here */];


/* --- REFERENCE HANDLING -------------------------------------------- */
// Default reference (°C). You can change it from Serial Monitor.
int ref = 33;                 // °C
// Allowed reference range (safety check)
const int ref_min = 24;        // °C
const int ref_max = 40;       // °C

/* --- TEMPERATURE FILTER -------------------------------------------- */
uint16_t ex[10] = {955,955,955,955,955,955,955,955,955,955};
uint8_t  t_samp = 10;          // ms between raw samples (distinct from Ts)
unsigned long s_t = 0;         // last sample timestamp
float X = 0;
int sumX = 0;
int sumY = 0;
uint8_t m = 10;

float temp_fil = 0.0f;         // filtered temperature (°C)
float temp_meas = 0.0f;        // measurement used by controller (°C)
double control;                // first member of control inputs vector
int control_action;            // procesed control action in range 0...255 (integer)

void setup() {
  Serial.begin(115200);
  delay(1000);

  /* --- DO NOT TOUCH THE TIMER BLOCK (matches identification template) --- */
  Timer0 = timerBegin(10000);
  if (!Timer0) {
    Serial.println("Failed to init timer!");
    while (1) {}
  }
  timerAttachInterrupt(Timer0, &Timer0_ISR);
  timerAlarm(Timer0, 1000, true, 0);   // 1000 ticks @ divider => 100 ms loop
  /* --- */

  pinMode(heat, OUTPUT);
  pinMode(temp, INPUT);

  s_t = millis();
}

void loop() {
  /* === Handle reference changes from Serial ===================== */
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() > 0) {
      int newRef = input.toInt();
      if (newRef >= ref_min && newRef <= ref_max) {
        ref = newRef;
      }
    }
  }

  /* === Control step on timer flag ================================ */
  if (flag) {
    // Acquire measurement
    temp_meas = temp_fil;

    /* --- TODO 3 --- */
    // === PLACE YOUR CONTROLLER HERE ===
    
    

    // === -------------------------- ===


    /* --- TODO 4 --- */
    /* = Round value of FIRST member of control action vector from MPC = */

    control_action = constrain(control_action, 0, 255);

    // Apply PWM to heater
    analogWrite(heat, control_action);

    // Print the measured data
    Serial.print(24);            Serial.print(" ");
    Serial.print(40);            Serial.print(" ");
    Serial.print(temp_meas, 2);  Serial.print(" ");
    Serial.print(ref);           Serial.print(" ");
    Serial.println(control_action);

    flag = false; 
  }

  /* === Temperature filtering (runs faster than control loop) ===== */
  if (millis() - s_t >= t_samp) {
    s_t = millis();
    sumX = 0;
    sumY = 0;

    for (int i = 1; i < m; i++) {
      ex[i - 1] = ex[i];
      sumX += ex[i] * (i);
      sumY += ex[i];
    }

    ex[m - 1] = analogRead(temp);
    sumX += ex[m - 1] * m;
    sumY += ex[m - 1];

    X = 2.0f / float(m) * (3.0f / (float(m) + 1.0f) * sumX - sumY);
    temp_fil = (float(X) * 3.3f / 4095.0f - 0.5f) / 0.01f;  // LM35-like
  }
}

