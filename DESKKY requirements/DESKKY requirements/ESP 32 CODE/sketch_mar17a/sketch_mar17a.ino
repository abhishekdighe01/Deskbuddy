#include <Wire.h>
#include <U8g2lib.h>

// SH1106 128x64 I2C OLED
U8G2_SH1106_128X64_NONAME_F_HW_I2C display(U8G2_R0);

// ---------- FACE DRAW FUNCTIONS ----------

void drawIdleEyesOpen() {
  display.clearBuffer();

  // Eyes
  display.drawCircle(35, 25, 8, U8G2_DRAW_ALL);
  display.drawCircle(93, 25, 8, U8G2_DRAW_ALL);
  display.drawDisc(35, 25, 3);
  display.drawDisc(93, 25, 3);

  // Neutral mouth
  display.drawLine(50, 48, 78, 48);

  display.sendBuffer();
}

void drawIdleEyesClosed() {
  display.clearBuffer();

  // Closed eyes
  display.drawLine(27, 25, 43, 25);
  display.drawLine(85, 25, 101, 25);

  // Neutral mouth
  display.drawLine(50, 48, 78, 48);

  display.sendBuffer();
}

void drawThinkingEyesOpen() {
  display.clearBuffer();

  // Eyes looking up
  display.drawCircle(35, 25, 8, U8G2_DRAW_ALL);
  display.drawCircle(93, 25, 8, U8G2_DRAW_ALL);
  display.drawDisc(33, 22, 3);
  display.drawDisc(91, 22, 3);

  // Thinking mouth
  display.drawCircle(64, 48, 3, U8G2_DRAW_ALL);

  display.sendBuffer();
}

void drawThinkingEyesClosed() {
  display.clearBuffer();

  // Closed eyes
  display.drawLine(27, 25, 43, 25);
  display.drawLine(85, 25, 101, 25);

  // Thinking mouth
  display.drawCircle(64, 48, 3, U8G2_DRAW_ALL);

  display.sendBuffer();
}

void drawSmileEyesOpen() {
  display.clearBuffer();

  // Eyes
  display.drawCircle(35, 25, 8, U8G2_DRAW_ALL);
  display.drawCircle(93, 25, 8, U8G2_DRAW_ALL);
  display.drawDisc(35, 25, 3);
  display.drawDisc(93, 25, 3);

  // Smile mouth
  display.drawArc(64, 40, 18, 10, 0, 180);

  display.sendBuffer();
}

void drawSmileEyesClosed() {
  display.clearBuffer();

  // Closed happy eyes
  display.drawLine(27, 23, 35, 27);
  display.drawLine(35, 27, 43, 23);

  display.drawLine(85, 23, 93, 27);
  display.drawLine(93, 27, 101, 23);

  // Smile mouth
  display.drawArc(64, 40, 18, 10, 0, 180);

  display.sendBuffer();
}

// ---------- BLINK LOGIC FOR 3 SECONDS ----------

void blinkExpressionFor3Sec(void (*openFace)(), void (*closedFace)()) {
  unsigned long startTime = millis();

  while (millis() - startTime < 3000) {
    openFace();
    delay(500);

    closedFace();
    delay(150);

    openFace();
    delay(500);
  }
}

// ---------- SETUP ----------

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);
  display.begin();
}

// ---------- LOOP ----------

void loop() {
  // Idle for 3 sec with blinking
  blinkExpressionFor3Sec(drawIdleEyesOpen, drawIdleEyesClosed);
  delay(500);

  // Thinking for 3 sec with blinking
  blinkExpressionFor3Sec(drawThinkingEyesOpen, drawThinkingEyesClosed);
  delay(500);

  // Smiling for 3 sec with blinking
  blinkExpressionFor3Sec(drawSmileEyesOpen, drawSmileEyesClosed);
  delay(500);
}