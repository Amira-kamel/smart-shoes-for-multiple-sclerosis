#include <Wire.h>
#include <MPU6050.h>
#include <math.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ===================== Shoe Configuration ===================================
String device_id = "";
String leg = "RIGHT";   // غيرها إلى LEFT في الحذاء الآخر

// ==================== IMU + FSR + Servo ====================
MPU6050 mpu;
Servo servoIMU;

// Pins IMU + FSR + LEDs
const int fsrPin = 34;           // FSR pin
const int servoPinIMU = 19;      // Servo for IMU abnormal
const int ledStance = 25;        // Green LED for STANCE
const int ledSwing  = 26;        // Red LED for SWING
const int ledAbnormal = 27;      // Yellow LED for IMU abnormal gait
const int ledFSRAbnormal = 14;   // Blue LED for FSR abnormal

// Thresholds
const int FSR_THRESHOLD = 500;
const float GYRO_SWING_THRESHOLD = 40;

// Angle thresholds (degrees)
const float PITCH_MAX = 25;
const float PITCH_MIN = -25;
const float ROLL_MAX  = 25;
const float ROLL_MIN  = -25;

// Servo angles IMU
const int SERVO_TIGHT_ANGLE = 180;
const int SERVO_RELAX_ANGLE = 0;

// FSR abnormal timing threshold
const unsigned long FSR_ABNORMAL_TIME = 4000; // 4 seconds

// Gait phases
enum GaitPhase {STANCE, SWING};
GaitPhase gaitPhase = STANCE;

// Complementary filter variables
float pitch = 0.0, roll = 0.0;
unsigned long lastTime = 0;

// Step timing
unsigned long lastStepTime = 0;
unsigned long stepInterval = 0;

// IMU abnormal tracking
bool wasAbnormal = false;
unsigned long abnormalStart = 0;
int abnormalCount = 0;

// FSR abnormal tracking
unsigned long fsrStateStart = 0;
bool fsrAbnormal = false;
int fsrAbnormalCount = 0;

// ==================== Sharp IR + Servo ====================
Servo servoIR;
const int sharpIRPin = 35;       // Sharp IR pin
const int servoPinIR = 18;       // Servo for IR
bool servoMoved = false;

const int numReadings = 15;
int readings[numReadings];
int readIndex = 0;
long total = 0;

// ==================== WiFi ====================
// const char *ssid = "HUAWEI nova 3e";
// const char *password = "3baf2e1000a5";
const char *ssid = "Omnia";
const char *password = "Laila17112023";
const char* serverURL = "http://10.185.84.138:8000";
const char* newServerURL = "http://10.185.84.138:5001/sensor-data"; // بورت السيرفر الجديد

// const char *ssid = "Amira";
// const char *password = "3baf2e1000a5";
// const char* serverURL = "http://172.26.218.11:8000";
// const char* newServerURL = "http://172.26.218.11:5001/sensor-data";

// Timing for Sharp IR updates
unsigned long lastIRUpdate = 0;
const unsigned long IR_INTERVAL = 5000; // 5 sec

// ==================== Helper Functions ====================
float readDistanceCM() {
  int analogValue = analogRead(sharpIRPin);

  total -= readings[readIndex];
  readings[readIndex] = analogValue;
  total += readings[readIndex];
  readIndex = (readIndex + 1) % numReadings;

  float average = total / (float)numReadings;
  float voltage = average * (3.3 / 4095.0);

  if (voltage < 0.45) voltage = 0.45;
  if (voltage > 2.6)  voltage = 2.6;

  float distance = 27.86 / (voltage - 0.42);
  distance = constrain(distance, 10, 80);

  Serial.print("ADC: "); Serial.print(analogValue);
  Serial.print(" | Volt: "); Serial.print(voltage, 2);
  Serial.print(" V | Distance: "); Serial.print(distance);
  Serial.println(" cm");

  return distance;
}

// ==================== Send data to new server ====================
// void sendDataToNewServer(int fsrValue, float pitchVal, float rollVal, unsigned long stepInt,
//                          bool abnormalIMU, bool abnormalFSR, int imuAbCount, int fsrAbCount, const char* detectionLabel) {
//   // Reconnect if WiFi dropped
//   if (WiFi.status() != WL_CONNECTED) {
//       Serial.println("⚠️ WiFi disconnected! Trying to reconnect...");
//       WiFi.reconnect();
//       unsigned long start = millis();
//       while (WiFi.status() != WL_CONNECTED && millis() - start < 5000) {
//           delay(500);
//           Serial.print(".");
//       }
//       Serial.println();
//       if (WiFi.status() != WL_CONNECTED) {
//           Serial.println("❌ WiFi reconnect failed, skipping POST");
//           return;
//       } else {
//           Serial.println("✅ WiFi reconnected!");
//       }
//   }

//   HTTPClient http;
//   http.begin(newServerURL);
//   http.addHeader("Content-Type", "application/json");
//   http.setTimeout(5000); // 5 ثانية timeout

//   StaticJsonDocument<256> jsonDoc;
//   jsonDoc["device_id"] = device_id;
//   jsonDoc["leg"] = leg;
//   jsonDoc["phase"] = (gaitPhase == STANCE ? "STANCE" : "SWING");
//   jsonDoc["fsr"] = fsrValue;
//   jsonDoc["pitch"] = pitchVal;
//   jsonDoc["roll"] = rollVal;
//   jsonDoc["step_interval"] = stepInt;
//   jsonDoc["abnormal_imu"] = (abnormalIMU ? "YES" : "NO");
//   jsonDoc["abnormal_fsr"] = (abnormalFSR ? "YES" : "NO");
//   jsonDoc["imu_abnormal_count"] = imuAbCount;
//   jsonDoc["fsr_abnormal_count"] = fsrAbCount;
//   jsonDoc["detection"] = detectionLabel;

//   String jsonStr;
//   serializeJson(jsonDoc, jsonStr);

//   int httpResponseCode = -1;
//   int attempts = 0;

//   while (attempts < 3 && httpResponseCode <= 0) {
//       httpResponseCode = http.POST(jsonStr);
//       if (httpResponseCode > 0) {
//           Serial.print("✅ Data sent to server, response code: ");
//           Serial.println(httpResponseCode);
//           break;
//       } else {
//           Serial.print("❌ POST failed, error code: ");
//           Serial.println(httpResponseCode);
//           attempts++;
//           Serial.print("Retrying (");
//           Serial.print(attempts);
//           Serial.println("/3)...");
//           delay(500);
//       }
//   }

//   if (httpResponseCode <= 0) {
//       Serial.println("❌ Failed to send data after 3 attempts");
//   }

//   http.end();
// }

void sendDataToNewServer(int fsrValue, float pitchVal, float rollVal, unsigned long stepInt,
                         bool abnormalIMU, bool abnormalFSR, int imuAbCount, int fsrAbCount, String detectionLabel) {

  if (WiFi.status() != WL_CONNECTED) {
      Serial.println("❌ WiFi disconnected");
      return;
  }

  HTTPClient http;
  http.begin(newServerURL);
  http.addHeader("Content-Type", "application/json");

  StaticJsonDocument<256> jsonDoc;

  jsonDoc["device_id"] = device_id;
  jsonDoc["leg"] = leg;
  jsonDoc["phase"] = (gaitPhase == STANCE ? "STANCE" : "SWING");
  jsonDoc["fsr"] = fsrValue;
  jsonDoc["pitch"] = pitchVal;
  jsonDoc["roll"] = rollVal;
  jsonDoc["step_interval"] = stepInt;
  jsonDoc["abnormal_imu"] = abnormalIMU ? "YES" : "NO";
  jsonDoc["abnormal_fsr"] = abnormalFSR ? "YES" : "NO";
  jsonDoc["imu_abnormal_count"] = imuAbCount;
  jsonDoc["fsr_abnormal_count"] = fsrAbCount;

  // ✅ FIX detection
  if (detectionLabel != "stairs" && detectionLabel != "normal") {
      detectionLabel = "normal";
  }
  jsonDoc["detection"] = detectionLabel;

  String jsonStr;
  serializeJson(jsonDoc, jsonStr);   // ✅ مهم جدًا

  int code = http.POST(jsonStr);

  Serial.print("Response code: ");
  Serial.println(code);

  if (code > 0) {
      Serial.println("✅ Sent OK");
  } else {
      Serial.println("❌ Send failed");
  }

  http.end();
}

// ==================== Setup ====================
void setup() {
  Serial.begin(115200);
  Wire.begin();
  mpu.initialize();

  // IMU + FSR + LEDs
  pinMode(ledStance, OUTPUT);
  pinMode(ledSwing, OUTPUT);
  pinMode(ledAbnormal, OUTPUT);
  pinMode(ledFSRAbnormal, OUTPUT);

  servoIMU.attach(servoPinIMU);
  servoIMU.write(SERVO_RELAX_ANGLE);

  if (mpu.testConnection()) {
    Serial.println("✅ MPU6050 connected!");
  } else {
    Serial.println("❌ MPU6050 connection failed!");
    while (1);
  }

  lastTime = millis();
  fsrStateStart = millis();

  // Sharp IR
  for (int i = 0; i < numReadings; i++) readings[i] = 0;
  servoIR.attach(servoPinIR);
  servoIR.write(0);

  // WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi connected");
  device_id = WiFi.macAddress();
  Serial.print("Device MAC Address: ");
  Serial.println(device_id);
    
}

// ==================== Loop ====================
void loop() {
  
  unsigned long currentTime = millis();

  // ===== IMU + FSR =====
  int16_t ax, ay, az, gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  float Axf = ax / 16384.0;
  float Ayf = ay / 16384.0;
  float Azf = az / 16384.0;
  float Gxf = gx / 131.0;
  float Gyf = gy / 131.0;

  float dt = (currentTime - lastTime) / 1000.0;
  if (dt <= 0) dt = 0.001;
  lastTime = currentTime;

  float accPitch = atan2(Ayf, sqrt(Axf*Axf + Azf*Azf)) * 180.0 / PI;
  float accRoll  = atan2(-Axf, Azf) * 180.0 / PI;

  const float ALPHA = 0.98;
  pitch = ALPHA * (pitch + Gyf * dt) + (1.0 - ALPHA) * accPitch;
  roll  = ALPHA * (roll  + Gxf * dt) + (1.0 - ALPHA) * accRoll;

  int fsrValue = analogRead(fsrPin);
  bool fsrPressed = (fsrValue > FSR_THRESHOLD);

  // Gait Phase Detection
  if (fsrPressed) {
    if (gaitPhase == SWING) {
      gaitPhase = STANCE;
      stepInterval = currentTime - lastStepTime;
      lastStepTime = currentTime;
    } else {
      gaitPhase = STANCE;
    }
  } else if (abs(Gyf) > GYRO_SWING_THRESHOLD) {
    gaitPhase = SWING;
  }

  // LED Control
  digitalWrite(ledStance, gaitPhase == STANCE ? HIGH : LOW);
  digitalWrite(ledSwing, gaitPhase == SWING ? HIGH : LOW);

//   // IMU Abnormal
//   bool abnormal = (pitch > PITCH_MAX || pitch < PITCH_MIN || roll > ROLL_MAX || roll < ROLL_MIN);

//   if (abnormal && !wasAbnormal) {
//       abnormalStart = currentTime;
//       servoIMU.write(SERVO_TIGHT_ANGLE);
//   }

//   static unsigned long lastIMUIncrement = 0;
//   if (abnormal) {
//       if (currentTime - lastIMUIncrement >= 1000) {
//           abnormalCount++;
//           lastIMUIncrement = currentTime;
//       }
//   } else {
//       lastIMUIncrement = currentTime;
//       servoIMU.write(SERVO_RELAX_ANGLE);
//   }


//   wasAbnormal = abnormal;
//   digitalWrite(ledAbnormal, abnormal ? HIGH : LOW);

    // IMU Abnormal
  bool abnormal = (pitch > PITCH_MAX || pitch < PITCH_MIN || roll > ROLL_MAX || roll < ROLL_MIN);

  static bool servoActivated = false;

    // حركة السيرفو
  if (abnormal && !servoActivated) {
       servoIMU.write(SERVO_TIGHT_ANGLE); // 180
       servoActivated = true;
    }

  if (!abnormal && servoActivated) {
        servoIMU.write(SERVO_RELAX_ANGLE); // 0
        servoActivated = false;
    }

    // عداد abnormal
  static unsigned long lastIMUIncrement = 0;
  if (abnormal) {
        if (currentTime - lastIMUIncrement >= 1000) {
            abnormalCount++;
            lastIMUIncrement = currentTime;
        }
    } else {
        lastIMUIncrement = currentTime;
    }

  digitalWrite(ledAbnormal, abnormal ? HIGH : LOW);

  // FSR Abnormal
  static bool lastFSRState = fsrPressed;
  if (fsrPressed != lastFSRState) {
      fsrStateStart = currentTime;
      fsrAbnormal = false;
      lastFSRState = fsrPressed;
  } else {
      if ((currentTime - fsrStateStart) > FSR_ABNORMAL_TIME) {
          if (!fsrAbnormal) {
              fsrAbnormal = true;
              fsrAbnormalCount++;
              Serial.println("⚠️ FSR abnormal detected (stuck too long)");
          }
      }
  }
  digitalWrite(ledFSRAbnormal, fsrAbnormal ? HIGH : LOW);
  Serial.print("Phase: "); Serial.print(gaitPhase == STANCE ? "STANCE " : "SWING ");
  Serial.print(" | FSR: "); Serial.print(fsrValue);
  Serial.print(" | Pitch: "); Serial.print(pitch,1);
  Serial.print("° | Roll: "); Serial.print(roll,1); Serial.print("°");
  Serial.print(" | StepInterval: "); Serial.print(stepInterval); Serial.print(" ms");
  Serial.print(" | Abnormal(IMU): "); Serial.print(abnormal ? "YES ⚠️" : "NO ✅");
  Serial.print(" | Abnormal(FSR): "); Serial.print(fsrAbnormal ? "YES ⚠️" : "NO ✅");
  Serial.print(" | IMU Abnormal Count: "); Serial.print(abnormalCount);
  Serial.print(" | FSR Abnormal Count: "); Serial.println(fsrAbnormalCount);

  // ===== Sharp IR + Server GET =====
  if (currentTime - lastIRUpdate >= IR_INTERVAL) {
      lastIRUpdate = currentTime;
      float distance_cm = readDistanceCM();

      if (WiFi.status() == WL_CONNECTED) {
          HTTPClient http;
          String url = String(serverURL) + "/get-detection?distance=" + String(distance_cm, 2);
          http.begin(url);
          int code = http.GET();
          // const char* label = "normal";  // default value
          String label = "normal";
          if (code > 0) {
              String response = http.getString();
              Serial.println("Server response:");
              Serial.println(response);

              StaticJsonDocument<200> respJson;
              DeserializationError error = deserializeJson(respJson, response);

              if (!error) {
                  // label = respJson["prediction"];
                  label = String((const char*)respJson["prediction"]);  
                  float confidence = respJson["confidence"];

                  Serial.print("✅ Detection: "); Serial.print(label);
                  Serial.print(" | Confidence: "); Serial.print(confidence); Serial.println(" %");

                //   if (strcmp(label, "stairs") == 0 && distance_cm >= 5 && distance_cm <= 30 && !servoMoved) {
                //       Serial.println("🟢 STAIRS + VALID DISTANCE → SERVO MOVE");
                //       servoIR.write(180);
                //       servoMoved = true;
                //       delay(500);
                //       servoIR.write(0);
                //   } else if (distance_cm > 25 || strcmp(label, "stairs") != 0) {
                //       servoIR.write(0);
                //       servoMoved = false;
                //   }
                static bool servoMoved = false;
                static unsigned long servoStartTime = 0;

                if (label == "stairs" && distance_cm >= 5 && distance_cm <= 30) {

                    // move to 180 مرة واحدة فقط
                    if (!servoMoved) {
                        servoIR.write(180);
                        servoStartTime = millis();
                        servoMoved = true;
                        Serial.println("🟢 SERVO MOVED TO 180");
                    }

                }

                // بعد 2 ثانية يرجع للوضع الطبيعي
                if (servoMoved && millis() - servoStartTime >= 1000) {
                    servoIR.write(0);
                    servoMoved = false;
                    Serial.println("🔵 SERVO BACK TO 0");
                }


                  // إرسال البيانات للسيرفر الجديد
                  // sendDataToNewServer(fsrValue, pitch, roll, stepInterval,
                  //                     abnormal, fsrAbnormal, abnormalCount, fsrAbnormalCount,
                  //                     label);

              } else {
                  Serial.println("⚠️ JSON parse error");
              }
          } else {
              Serial.print("❌ HTTP GET error: "); Serial.println(code);
          }

          sendDataToNewServer(
              fsrValue,
              pitch,
              roll,
              stepInterval,
              abnormal,
              fsrAbnormal,
              abnormalCount,
              fsrAbnormalCount,
              label   // String ✅
          );
          http.end();
      }
  }

  delay(50);
}
