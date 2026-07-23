#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <U8g2lib.h>

// ---------------- WIFI ----------------
const char* ssid = "vivo Y21";
const char* password = "ananthon29";
h
// ---------------- BACKEND URL ----------------
const char* serverUrl = "https://dessky.onrender.com/ask";

// ---------------- OLED ----------------
U8G2_SH1106_128X64_NONAME_F_HW_I2C display(U8G2_R0);

// ---------------- DEBUG ----------------
bool showDebug = false;

// ---------------- FACE STATE ----------------
enum FaceState {
  FACE_IDLE,
  FACE_THINKING
};

FaceState currentFace = FACE_IDLE;

unsigned long lastBlinkTime = 0;
bool eyesClosed = false;
const unsigned long blinkInterval = 2200;
const unsigned long blinkDuration = 180;

// ---------------- OLED FACE DRAWING ----------------

void drawEyeFrames() {
  display.drawRFrame(8, 8, 48, 28, 6);
  display.drawRFrame(72, 8, 48, 28, 6);
}

void drawNeutralMouth() {
  display.drawLine(52, 52, 76, 52);
}

void drawIdleEyesOpen() {
  display.clearBuffer();

  drawEyeFrames();

  display.drawDisc(32, 22, 4);
  display.drawDisc(96, 22, 4);

  drawNeutralMouth();

  display.sendBuffer();
}

void drawIdleEyesClosed() {
  display.clearBuffer();

  display.drawRFrame(8, 8, 48, 28, 6);
  display.drawRFrame(72, 8, 48, 28, 6);

  display.drawLine(18, 22, 46, 22);
  display.drawLine(82, 22, 110, 22);

  drawNeutralMouth();

  display.sendBuffer();
}

void drawThinkingEyesOpen() {
  display.clearBuffer();

  drawEyeFrames();

  display.drawDisc(26, 18, 4);
  display.drawDisc(90, 18, 4);

  display.drawCircle(64, 52, 3, U8G2_DRAW_ALL);

  display.sendBuffer();
}

void drawThinkingEyesClosed() {
  display.clearBuffer();

  display.drawRFrame(8, 8, 48, 28, 6);
  display.drawRFrame(72, 8, 48, 28, 6);

  display.drawLine(18, 22, 46, 22);
  display.drawLine(82, 22, 110, 22);

  display.drawCircle(64, 52, 3, U8G2_DRAW_ALL);

  display.sendBuffer();
}

// ---------------- FACE CONTROL ----------------

void showCurrentFace() {
  if (currentFace == FACE_IDLE) {
    if (eyesClosed) drawIdleEyesClosed();
    else drawIdleEyesOpen();
  } else if (currentFace == FACE_THINKING) {
    if (eyesClosed) drawThinkingEyesClosed();
    else drawThinkingEyesOpen();
  }
}

void setFace(FaceState newFace) {
  currentFace = newFace;
  eyesClosed = false;
  lastBlinkTime = millis();
  showCurrentFace();
}

void updateBlinkingFace() {
  unsigned long now = millis();

  if (!eyesClosed && (now - lastBlinkTime >= blinkInterval)) {
    eyesClosed = true;
    showCurrentFace();
    lastBlinkTime = now;
  }
  else if (eyesClosed && (now - lastBlinkTime >= blinkDuration)) {
    eyesClosed = false;
    showCurrentFace();
    lastBlinkTime = now;
  }
}

// ---------------- WIFI ----------------

void connectWiFi() {
  Serial.print("Connecting to WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Connected!");
  Serial.print("ESP IP: ");
  Serial.println(WiFi.localIP());
}

void ensureWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.println("WiFi lost. Reconnecting...");

  WiFi.disconnect();
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi reconnected!");
}

// ---------------- SERIAL UI ----------------

void printSeparator() {
  Serial.println("--------------------------------------------------");
}

void printWrappedText(String text, int lineLength = 55) {
  while (text.length() > 0) {
    if (text.length() <= lineLength) {
      Serial.println(text);
      break;
    }

    int splitIndex = text.lastIndexOf(' ', lineLength);
    if (splitIndex == -1) splitIndex = lineLength;

    Serial.println(text.substring(0, splitIndex));
    text = text.substring(splitIndex);
    text.trim();
  }
}

// ---------------- ASK AI ----------------

String askAI(String question) {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(30000);

  if (!http.begin(client, serverUrl)) {
    return "Could not start connection.";
  }

  http.addHeader("Content-Type", "application/json");

  StaticJsonDocument<256> reqDoc;
  reqDoc["question"] = question;

  String requestBody;
  serializeJson(reqDoc, requestBody);

  int httpCode = http.POST(requestBody);

  if (httpCode <= 0) {
    String err = http.errorToString(httpCode);
    http.end();
    return "Connection failed: " + err;
  }

  if (showDebug) {
    Serial.print("HTTP Code: ");
    Serial.println(httpCode);
  }

  String response = http.getString();
  http.end();

  if (showDebug) {
    Serial.println("Raw response:");
    Serial.println(response);
  }

  DynamicJsonDocument resDoc(8192);
  DeserializationError error = deserializeJson(resDoc, response);

  if (error) {
    return "Could not read server response.";
  }

  if (resDoc.containsKey("answer")) {
    return resDoc["answer"].as<String>();
  }

  if (resDoc.containsKey("details")) {
    return resDoc["details"].as<String>();
  }

  return "No answer received.";
}

// ---------------- SETUP ----------------

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(21, 22);
  display.begin();

  setFace(FACE_IDLE);

  connectWiFi();

  printSeparator();
  Serial.println("DeskBuddy Chat is Ready");
  Serial.println("Type your question and press Enter");
  printSeparator();
}

// ---------------- LOOP ----------------

void loop() {
  ensureWiFi();
  updateBlinkingFace();

  if (Serial.available()) {
    String question = Serial.readStringUntil('\n');
    question.trim();

    if (question.length() == 0) return;

    printSeparator();
    Serial.print("You: ");
    Serial.println(question);
    Serial.println();

    setFace(FACE_THINKING);
    Serial.println("DeskBuddy is thinking...");
    Serial.println();

    String answer = askAI(question);

    Serial.println("DeskBuddy:");
    printWrappedText(answer);

    printSeparator();
    Serial.println();

    setFace(FACE_IDLE);
  }
}