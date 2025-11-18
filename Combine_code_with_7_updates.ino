/* =============================================================================
   MINI ARCADE - FULL HARDWARE TEST MENU (SCROLLING VERSION)
   ---------------------------------------------------------------------------
   Hardware: Arduino Nano
   Purpose : Allows students to test each circuit component individually
             using a simple OLED menu, with navigation via potentiometer
             and control via LEFT (start) and RIGHT (stop/back) buttons.

   COMPONENTS & CONNECTIONS:
   * OLED (SH1106 128x64)  → I2C SDA/SCL pins (A4/A5)
   * Potentiometer (A0)    → used to scroll menu
   * LEFT BTN (D4)         → Start selected test
   * RIGHT BTN (D2)        → Stop test / Return to menu
   * Buzzer (via NPN)      → D3
   * Haptic Motor          → D5
   * Ultrasonic Sensor     → Trigger D7, Echo D6
   * LDR (with pulldown)   → A1
   ---------------------------------------------------------------------------
   Notes:
     - Buttons use external pull-down resistors so pressed = HIGH.
     - Buzzer negative is connected to NPN transistor collector; base driven from D3.
   =============================================================================
*/

#include <U8glib.h>

#define POT_PIN A0
#define LEFT_BTN 4
#define RIGHT_BTN 2
#define BUZZER_PIN 3
#define HAPTIC_PIN 5
#define ECHO_PIN 6
#define TRIG_PIN 7
#define LDR_PIN A1

U8GLIB_SH1106_128X64 u8g(U8G_I2C_OPT_NONE);

// --- Menu items ---
const char* menuItems[] = {
  "1. OLED Test",
  "2. Buttons Test",
  "3. Buzzer Test",
  "4. LDR Test",
  "5. Potentiometer",
  "6. Ultrasonic",
  "7. Haptic Motor"
};
const int totalItems = sizeof(menuItems) / sizeof(menuItems[0]);

int selectedItem = 0;   // currently highlighted menu index
int scrollOffset = 0;   // top-most visible item index for scrolling window

bool testRunning = false; // true while an individual test is active

// ------------------------- setup()
void setup() {
  pinMode(LEFT_BTN, INPUT);
  pinMode(RIGHT_BTN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(HAPTIC_PIN, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  Serial.begin(9600);
}

// ------------------------- main loop
void loop() {
  if (testRunning) return;

  updateSelection();  // read pot and compute selectedItem
  showMenu();         // draw menu

  // Start the selected test when LEFT button is pressed
  if (digitalRead(LEFT_BTN) == HIGH) {
    delay(200); // debounce
    runTest(selectedItem);
  }
}

// ------------------------- updateSelection()
// Reversed scroll direction: turning potentiometer clockwise moves UP (lower index).
void updateSelection() {
  int potValue = analogRead(POT_PIN);

  potValue = 1023 - potValue;   // reverse direction

  // Force extended effective range
  // Any value above 850 will be considered MAX
  if (potValue > 850) potValue = 1023;
  if (potValue < 150) potValue = 0;

  selectedItem = map(potValue, 0, 1023, 0, totalItems - 1);

  // Scroll limits (correct)
  if (selectedItem < scrollOffset)
      scrollOffset = selectedItem;

  if (selectedItem > scrollOffset + 4)
      scrollOffset = selectedItem - 4;

  // Ensure scrollOffset never exceeds maximum window
  if (scrollOffset > totalItems - 5)
      scrollOffset = totalItems - 5;
}

// ------------------------- showMenu()
// Draws up to 5 visible menu items with scrolling
void showMenu() {
  u8g.firstPage();
  do {

    // --- Note (two-line) ---
    u8g.setFont(u8g_font_5x8);
    u8g.drawStr(0, 8,  "(Note:- Press left");
    u8g.drawStr(0, 16, "button to select item)");

    // --- Menu title ---
    u8g.setFont(u8g_font_6x10);
    u8g.drawStr(0, 24, "Select Test Item:");

    // --- Menu items (start slightly higher so all 5 fit) ---
    for (int i = 0; i < 5; i++) {
      int itemIndex = scrollOffset + i;
      if (itemIndex >= totalItems) break;

      int y = 32 + i * 8;   // <-- FIXED HEIGHT

      if (itemIndex == selectedItem) {
        u8g.drawStr(0, y, ">");
      }
      u8g.drawStr(10, y, menuItems[itemIndex]);
    }

    // --- Scroll indicators ---

    // UP ARROW (▲) - correct orientation
    if (scrollOffset > 0) {
      u8g.drawTriangle(
        121, 20,   // top point
        116, 26,   // bottom-left
        126, 26    // bottom-right
      );
    }

    // DOWN ARROW (▼) - correct orientation
    if (scrollOffset + 5 < totalItems) {
      u8g.drawTriangle(
        121, 60,   // bottom point
        116, 54,   // top-left
        126, 54    // top-right
      );
    }

  } while (u8g.nextPage());
}
// ------------------------- runTest()
void runTest(int item) {
  testRunning = true;
  switch (item) {
    case 0: oledTest(); break;
    case 1: buttonsTest(); break;
    case 2: buzzerTest(); break;
    case 3: ldrTest(); break;
    case 4: potTest(); break;
    case 5: ultrasonicTest(); break;
    case 6: hapticTest(); break;
  }
  testRunning = false;
}

// ------------------------- TESTS -------------------------

// --- OLED TEST (Improved Dead-Pixel Test) ---
void oledTest() {
  while (digitalRead(RIGHT_BTN) == LOW) {

    // --- Step 1: Full WHITE screen ---
    u8g.firstPage();
    do {
      u8g.drawBox(0, 0, 128, 64);  // fill everything
    } while (u8g.nextPage());
    delay(800);

    // --- Step 2: Full BLACK screen ---
    u8g.firstPage();
    do {
      // nothing drawn = black screen
    } while (u8g.nextPage());
    delay(800);

    // --- Step 3: Instructions screen ---
    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_6x10);
      u8g.drawStr(4, 18, "OLED Pixel Test");
      u8g.drawStr(4, 32, "Screen flashed WHITE");
      u8g.drawStr(4, 44, "then BLACK.");
      u8g.drawStr(4, 60, "Dead pixels?RIGHT=Exit");
    } while (u8g.nextPage());

    delay(200);
  }
}
// --- BUTTONS TEST ---
void buttonsTest() {
  unsigned long pressStart = 0;
  bool exiting = false;

  while (!exiting) {

    bool leftState = digitalRead(LEFT_BTN);
    bool rightState = digitalRead(RIGHT_BTN);

    // -------- EXIT CONDITION (Long press RIGHT for >1s) --------
    if (rightState == HIGH) {
      if (pressStart == 0) pressStart = millis();
      if (millis() - pressStart > 1000) {
        exiting = true;
      }
    } else {
      pressStart = 0;
    }

    // -------- DRAW SCREEN --------
    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_6x10);

      u8g.drawStr(8, 12, "Buttons Test");
      u8g.drawStr(8, 26, "Press LEFT / RIGHT");

      // Left button status
      u8g.drawStr(8, 36, "LEFT:");
      u8g.drawStr(48, 36, leftState ? "PRESSED" : "released");

      // Right button status
      u8g.drawStr(8, 48, "RIGHT:");
      u8g.drawStr(48, 48, rightState ? "PRESSED" : "released");

      // ---- Exit instruction (BOTTOM LINE, always visible) ----
      u8g.drawStr(8, 56, "Right LongPress=Exit");

    } while (u8g.nextPage());

    delay(35);
  }
}
// --- BUZZER TEST ---
void buzzerTest() {
  while (digitalRead(RIGHT_BTN) == LOW) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(200);
    digitalWrite(BUZZER_PIN, LOW);
    delay(200);
  }
}

// --- LDR TEST ---
void ldrTest() {
  while (digitalRead(RIGHT_BTN) == LOW) {
    int value = analogRead(LDR_PIN);
    int barLength = map(value, 0, 1023, 0, 120);

    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_6x10);
      u8g.drawStr(12, 14, "LDR Test");

      // Draw Bar Graph
      u8g.drawFrame(4, 30, 120, 10);
      u8g.drawBox(4, 30, barLength, 10);

      // Display Value
      char buf[20];
      sprintf(buf, "Value: %d", value);
      u8g.drawStr(12, 52, buf);

      u8g.drawStr(8, 62, "Press RIGHT to exit");
    } while (u8g.nextPage());

    Serial.print("LDR: ");
    Serial.println(value);
    delay(150);
  }
}

// --- POTENTIOMETER TEST ---
void potTest() {
  while (digitalRead(RIGHT_BTN) == LOW) {

    int value = analogRead(POT_PIN);

    // Clockwise → Higher value → Longer bar
    int barLength = map(value, 0, 1023, 0, 120);

    // Estimate resistance (10k potentiometer)
    long resistance = (long)value * 10000L / 1023L;   // integer math

    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_6x10);
      u8g.drawStr(6, 14, "Potentiometer");

      // Bar graph (visual magnitude)
      u8g.drawFrame(4, 28, 120, 10);
      u8g.drawBox(4, 28, barLength, 10);

      // Show resistance only
      char rBuf[22];
      sprintf(rBuf, "R = %ld ohm", resistance);
      u8g.drawStr(6, 62, rBuf);

    } while (u8g.nextPage());

    Serial.print("Resistance: ");
    Serial.println(resistance);

    delay(120);
  }
}

// --- ULTRASONIC TEST ---
void ultrasonicTest() {
  while (digitalRead(RIGHT_BTN) == LOW) {
    // Trigger ultrasonic pulse
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    // Measure echo duration
    long duration = pulseIn(ECHO_PIN, HIGH);
    int distance = duration * 0.034 / 2; // Convert to cm

    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_6x13);
      char buf[20];
      sprintf(buf, "Dist: %d cm", distance);
      u8g.drawStr(10, 20, "Ultrasonic Test");
      u8g.drawStr(10, 40, buf);
      u8g.setFont(u8g_font_6x10);
      u8g.drawStr(8, 58, "Press RIGHT to exit");
    } while (u8g.nextPage());

    Serial.print("Distance: ");
    Serial.println(distance);
    delay(250);
  }
}

// --- HAPTIC MOTOR TEST (Interactive + Animation) ---
void hapticTest() {
  bool motorOn = false;       // motor state
  int animPos = 0;            // animation position
  int direction = 1;          // animation direction (left-right)

  while (digitalRead(RIGHT_BTN) == LOW) {

    // Read potentiometer → controls speed (lower = fast, higher = slow)
    int potValue = analogRead(POT_PIN);
    int speedDelay = map(potValue, 0, 1023, 20, 200);   // animation + vibration rate

    // LEFT BUTTON toggles motor ON/OFF
    if (digitalRead(LEFT_BTN) == HIGH) {
      motorOn = !motorOn;
      delay(250);  // debounce
    }

    // Update motor state
    if (motorOn)
      digitalWrite(HAPTIC_PIN, HIGH);
    else
      digitalWrite(HAPTIC_PIN, LOW);

    // Update animation only when motor is ON
    if (motorOn) {
      animPos += direction;

      // Bounce animation inside a 100px range
      if (animPos > 100) direction = -1;
      if (animPos < 0) direction = 1;
    }

    // --- Draw UI ---
    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_6x10);
      u8g.drawStr(8, 12, "Haptic Motor Test");

      // Motor status
      u8g.drawStr(8, 28, motorOn ? "Status: ON" : "Status: OFF");

      // Speed indicator
      u8g.drawStr(8, 42, "Speed:");
      int spBar = map(potValue, 0, 1023, 0, 80);
      u8g.drawFrame(52, 34, 80, 10);
      u8g.drawBox(52, 34, spBar, 10);

       // Animation bar (now safely above footer)
      if (motorOn) {
        u8g.drawBox(10 + animPos, 48, 20, 6);  
      } else {
        u8g.drawFrame(10, 48, 100, 6);          // idle frame
      }

      // Footer message (bottom, clean)
      u8g.drawStr(8, 62, "LEFT=Toggle,RIGHT=Exit");

    } while (u8g.nextPage());

    delay(speedDelay);
  }

  // Turn motor OFF on exit
  digitalWrite(HAPTIC_PIN, LOW);
}
