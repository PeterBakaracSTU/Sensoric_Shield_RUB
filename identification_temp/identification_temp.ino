/*
  =====================================================================
  IDENTIFICATION TEMPLATE for Sensoric Shi-3-ld
  =====================================================================
  What this sketch does
  ---------------------
  * Runs a 100 ms (10 Hz) loop driven by a hardware timer.
  * Applies a preplanned sequence of heater PWM values (step test).
  * Reads and filters temperature from the analog sensor.
  * Drives the heater using PWM (0..255).

  How to use
  ----------
  1) Fill the TODOs:
     - TODO 1: Select the correct HEAT pin for your board.
     - TODO 2: Define the experiment plan: spans[] and actions[].
  2) Open Serial Monitor (115200). 

  Notes
  -----
  * Don't touch the timer block.
  * spans[] are control-loop indices at which the control changes.
    With Ts = 0.1 s, index 100 means t = 10.0 s.
  * actions[] are the PWM values (0..255). actions[0] is the initial value.
  =====================================================================
*/

#include <math.h>

/* --- TODO 1 --- */
/* --- PINOUT (adjust to your board) --------------------------------- */
// For WROOM 2 use 48; for WROOM 1 use 37
//#define heat 48            // ← uncomment for WROOM 2
#define heat 37              // ← default: WROOM 1
#define temp 4               // temperature sensor pin (do not change)

/* --- LOOP TIMING & STATE ------------------------------------------- */
volatile bool flag = true;    // set in ISR when a step should execute
int   time_control = 0;       // control-loop step counter (0,1,2,...)
float time_el      = 0.0f;    // elapsed time [s]
/* --- Don't touch the timer ----------------------------------------- */
hw_timer_t *Timer0 = NULL;
void IRAM_ATTR Timer0_ISR() { flag = true; }
/* --- */

/* --- CONTROL VARIABLES --------------------------------------------- */
int control_action      = 0;  // PWM actually written (0..255)
int u                   = 0;  // planned control (before rounding/clamp)

/* --- TODO 2 --- */
/* --- EXPERIMENT PLAN: spans[] & actions[] -------------------------- */
/*
   Define when to change the control and to which value.

   * spans[k] : the control-loop index at which we switch to actions[k+1]
                (i.e., after spans[k] * 0.1 s of elapsed time).
   * actions  : PWM values (0..255). actions[0] is applied at t = 0.

*/
const int N_STEPS = /* your number of steps */;
int spans[N_STEPS]     = { /* put your time steps here */ };
int actions[N_STEPS+1] = { /* put your control inputs here */ };

/* --- TEMPERATURE FILTER -------------------------------------------- */
uint16_t ex[10] = {955,955,955,955,955,955,955,955,955,955};
uint8_t  t_samp = 10;       // ms between raw samples (distinct from 100 ms loop)
unsigned long s_t = 0;      // last sample timestamp
int X = 0;
int sumX = 0;
int sumY = 0;
uint8_t m = 10;
float temp_fil = 0.0f;      // filtered temperature [°C]


void setup() {
  Serial.begin(115200);
  delay(1000);

  /* --- DO NOT TOUCH THE TIMER BLOCK --- */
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

  // Apply initial planned action (actions[0])
  if ((sizeof(actions)/sizeof(actions[0])) > 0) {
    u = actions[0];
  }
  s_t = millis();
}

void loop() {
  if (flag) {
    // Change control at specified indices
    for (int k = 0; k < N_STEPS; k++) {
      if (time_control == spans[k]) {
        u = actions[k + 1];           // switch to the next planned action
      }
    }

    // Convert planned action to actuator command
    control_action = round(u);
    control_action = constrain(control_action, 0, 255);

    // Apply to heater
    analogWrite(heat, control_action);

    // Print the measured data
    // time [s], temperature [°C], control_action [0..255]
    Serial.print(time_el, 1);  Serial.print(",");
    Serial.print(temp_fil, 2); Serial.print(",");
    Serial.println(control_action);

    // Advance time & step
    time_el += 0.1f;   // 100 ms per control step
    time_control++;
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
