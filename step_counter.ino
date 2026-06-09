#define BLYNK_TEMPLATE_ID "TMPL6H4Jiri03"
#define BLYNK_TEMPLATE_NAME "step counter"
#define BLYNK_AUTH_TOKEN "oCkCpi3s6r2dG_bJDeYWBjI9N_qYZ4l2"

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1

// WiFi credentials
const char* ssid     = "Micro";
const char* password = "00000000";

Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

BlynkTimer timer;

// Step detection variables
float threshold = 0.8;
const int bufferLength = 15;
float accelMagnitudeBuffer[bufferLength] = {0};
int bufferIndex = 0;
int stepCount = 0;
bool stepDetected = false;
const unsigned long debounceDelay = 300;   // milliseconds
unsigned long lastStepTime = 0;

void sendStepCount() {
  Blynk.virtualWrite(V0, stepCount);
  updateOledDisplay();
}

BLYNK_WRITE(V1) {
  if (param.asInt() == 1) {
    stepCount = 0;
    sendStepCount();
    Serial.println("Step count reset from Blynk app!");
    Blynk.virtualWrite(V1, 0);  // reset button state
  }
}

void updateOledDisplay() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println("Steps:");
  display.setTextSize(3);
  display.setCursor(20, 30);
  display.println(stepCount);
  display.display();
}

void detectSteps() {
  sensors_event_t event;
  accel.getEvent(&event);

  float magnitude = sqrt(
    event.acceleration.x * event.acceleration.x +
    event.acceleration.y * event.acceleration.y +
    event.acceleration.z * event.acceleration.z
  );

  float deviation = abs(magnitude - 9.8f);

  // Update moving average buffer
  accelMagnitudeBuffer[bufferIndex] = deviation;
  bufferIndex = (bufferIndex + 1) % bufferLength;

  float sum = 0;
  for (int i = 0; i < bufferLength; i++) {
    sum += accelMagnitudeBuffer[i];
  }
  float avgDeviation = sum / bufferLength;

  unsigned long now = millis();

  // Step detection logic
  if (avgDeviation > threshold && !stepDetected &&
      (now - lastStepTime > debounceDelay)) {
    stepDetected = true;
  }

  if (avgDeviation < threshold && stepDetected) {
    stepCount++;
    lastStepTime = now;
    stepDetected = false;

    Serial.print("Step → ");
    Serial.println(stepCount);

    updateOledDisplay();
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\nStarting...");

  Wire.begin();

  if (!accel.begin()) {
    Serial.println("ADXL345 not found! Check wiring.");
    while (true) delay(10);
  }
  accel.setRange(ADXL345_RANGE_16_G);
  Serial.println("ADXL345 initialized.");

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 init failed");
    while (true) delay(10);
  }
  display.clearDisplay();
  display.display();
  Serial.println("OLED initialized.");

  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi ");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect();
  Serial.println(Blynk.connected() ? "Blynk connected" : "Blynk connection failed");

  timer.setInterval(5000L, sendStepCount);

  updateOledDisplay();  // show initial 0
}

void loop() {
  Blynk.run();
  timer.run();
  detectSteps();
  delay(50);
}