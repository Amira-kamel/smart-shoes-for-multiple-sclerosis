#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>

// إعدادات الكاميرا - عدل حسب لوحتك
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// // إعدادات WiFi
const char *ssid = "Omnia";
const char *password = "Laila17112023";
const char* serverURL = "http://10.185.84.138:8000";

// const char *ssid = "Amira";
// const char *password = "3baf2e1000a5";
// const char* serverURL = "http://10.88.172.138:8000";

unsigned long lastCaptureTime = 0;
const unsigned long CAPTURE_INTERVAL = 5000; // 5 ثانية

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();
  
  delay(1000); // تأخير لاستقرار الطاقة
  
  Serial.println("🚀 Starting ESP32 Camera System");
  if (!setupCamera()) {
    Serial.println("❌ Camera Setup Failed! Will try WiFi only...");
  }
  
  if (!connectWiFi()) {
    Serial.println("❌ WiFi Connection Failed!");
    while(1) {
      delay(1000);
      Serial.print(".");
    }
  }
  
  Serial.println("✅ System Ready for Stairs Detection");
}

bool setupCamera() {
  // إيقاف WiFi مؤقتاً أثناء تهيئة الكاميرا
  WiFi.mode(WIFI_OFF);
  delay(100);
  
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  
  config.xclk_freq_hz = 5000000; // 5MHz لثبات أفضل
  
  // استخدام RGB565
  config.pixel_format = PIXFORMAT_RGB565;
  
  // إعدادات متوافقة مع الذاكرة
  if (psramFound() && ESP.getFreePsram() > 2000000) {
    config.frame_size = FRAMESIZE_QVGA; // 320x240
    config.fb_count = 2;
    config.grab_mode = CAMERA_GRAB_LATEST;
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.frame_size = FRAMESIZE_QQVGA; // 160x120
    config.fb_count = 1;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    config.fb_location = CAMERA_FB_IN_DRAM;
  }

  esp_err_t err = ESP_FAIL;
  int attempts = 0;
  
  // محاولات متعددة لتهيئة الكاميرا
  while (err != ESP_OK && attempts < 3) {
    Serial.printf("🔄 Camera init attempt %d\n", attempts + 1);
    err = esp_camera_init(&config);
    
    if (err != ESP_OK) {
      Serial.printf("❌ Attempt %d failed: 0x%x\n", attempts + 1, err);
      delay(500);
      attempts++;
      
      // تقليل الإعدادات في المحاولات اللاحقة
      if (attempts >= 1) {
        config.frame_size = FRAMESIZE_QQVGA;
        config.xclk_freq_hz = 2000000;
      }
    }
  }
  
  if (err != ESP_OK) {
    Serial.println("❌ Camera init failed after all attempts");
    WiFi.mode(WIFI_STA);
    return false;
  }

  sensor_t *s = esp_camera_sensor_get();
  if (s != NULL) {
    s->set_brightness(s, 0);
    s->set_contrast(s, 0);
    s->set_saturation(s, 0);
    s->set_special_effect(s, 0);
    s->set_whitebal(s, 1);
    s->set_gain_ctrl(s, 1);
    s->set_exposure_ctrl(s, 1);
    s->set_quality(s, 10);
  }

  Serial.println("✅ Camera initialized successfully");
  
  // إعادة تشغيل WiFi
  WiFi.mode(WIFI_STA);
  return true;
}

bool connectWiFi() {
  WiFi.begin(ssid, password);
  WiFi.setSleep(false);
  
  Serial.print("📡 Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected Successfully");
    Serial.print("📶 IP Address: ");
    Serial.println(WiFi.localIP());
    return true;
  } else {
    Serial.println("\n❌ WiFi Connection Failed");
    return false;
  }
}

// bool testServerConnection() {
//   HTTPClient http;
//   String testURL = String(serverURL) + "/test-connection";
  
//   Serial.print("🔗 Testing server connection: ");
//   Serial.println(testURL);
  
//   http.begin(testURL);
//   http.setTimeout(10000);
//   http.addHeader("Connection", "close");
  
//   int responseCode = http.GET();
  
//   if (responseCode > 0) {
//     String response = http.getString();
//     Serial.printf("✅ Server Connection: %d - %s\n", responseCode, response.c_str());
//     http.end();
//     return true;
//   } else {
//     Serial.printf("❌ Server Connection Failed: %d\n", responseCode);
//     http.end();
//     return false;
//   }
// }

void loop() {
  if (millis() - lastCaptureTime >= CAPTURE_INTERVAL) {
    captureAndSendImage();
    lastCaptureTime = millis();
  }
  
  // مراقبة حالة WiFi
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠ WiFi disconnected, attempting to reconnect...");
    connectWiFi();
  }
  
  delay(1000);
}

void captureAndSendImage() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ Not Connected To WiFi");
    return;
  }

  // التحقق من الاتصال بالخادم أولاً
  // if (!testServerConnection()) {
  //   Serial.println("⚠ Skipping image capture - server unavailable");
  //   return;
  // }

  Serial.println("📸 Capturing Image...");
  
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("❌ Failed To Capture Image");
    return;
  }

  Serial.printf("🖼 Image Size: %d bytes\n", fb->len);
  Serial.printf("📐 Dimensions: %dx%d\n", fb->width, fb->height);
  Serial.printf("📊 Format: %s\n", getFormatName(fb->format));

  // استخدام الطريقة المحسنة للإرسال
  if (sendToServerMultipart(fb->buf, fb->len, fb->width, fb->height)) {
    Serial.println("✅ Image Sent Successfully");
  } else {
    Serial.println("❌ Failed To Send Image");
  }

  esp_camera_fb_return(fb);
}

const char* getFormatName(int format) {
  switch(format) {
    case PIXFORMAT_RGB565: return "RGB565";
    case PIXFORMAT_YUV422: return "YUV422";
    case PIXFORMAT_GRAYSCALE: return "GRAYSCALE";
    case PIXFORMAT_JPEG: return "JPEG";
    default: return "UNKNOWN";
  }
}

bool sendToServerMultipart(uint8_t* image_data, size_t image_size, int width, int height) {
  HTTPClient http;
  
  String fullURL = String(serverURL) + "/predict-binary";
  
  Serial.print("🔄 Sending to: ");
  Serial.println(fullURL);
  Serial.printf("📦 Image size: %d bytes\n", image_size);
  
  http.begin(fullURL);
  
  // استخدام multipart/form-data
  String boundary = "ESP32CameraBoundary";
  http.addHeader("Content-Type", "multipart/form-data; boundary=" + boundary);
  http.addHeader("Connection", "close");
  
  // بناء body ال request
  String body = "";
  body += "--" + boundary + "\r\n";
  body += "Content-Disposition: form-data; name=\"image_data\"; filename=\"camera_capture.bin\"\r\n";
  body += "Content-Type: application/octet-stream\r\n\r\n";
  
  String body_end = "\r\n--" + boundary + "\r\n";
  body_end += "Content-Disposition: form-data; name=\"width\"\r\n\r\n";
  body_end += String(width) + "\r\n";
  
  body_end += "--" + boundary + "\r\n";
  body_end += "Content-Disposition: form-data; name=\"height\"\r\n\r\n";
  body_end += String(height) + "\r\n";
  
  body_end += "--" + boundary + "\r\n";
  body_end += "Content-Disposition: form-data; name=\"format\"\r\n\r\n";
  body_end += "RGB565\r\n";
  
  body_end += "--" + boundary + "--\r\n";
  
  // حساب الحجم الكلي
  size_t total_size = body.length() + image_size + body_end.length();
  
  // إنشاء buffer كامل
  uint8_t* full_payload = (uint8_t*)malloc(total_size);
  if (!full_payload) {
    Serial.println("❌ Failed to allocate memory");
    http.end();
    return false;
  }
  
  // تجميع البيانات
  size_t pos = 0;
  memcpy(full_payload + pos, body.c_str(), body.length());
  pos += body.length();
  memcpy(full_payload + pos, image_data, image_size);
  pos += image_size;
  memcpy(full_payload + pos, body_end.c_str(), body_end.length());
  
  Serial.printf("📤 Total payload: %d bytes\n", total_size);
  
  // إرسال مع إعادة المحاولة
  int maxRetries = 3;
  int retryCount = 0;
  int httpResponseCode = -1;
  String response = "";
  
  while (retryCount < maxRetries) {
    Serial.printf("🔄 Attempt %d/%d\n", retryCount + 1, maxRetries);
    
    httpResponseCode = http.POST(full_payload, total_size);
    
    if (httpResponseCode > 0) {
      response = http.getString();
      break;
    } else {
      Serial.printf("❌ Attempt failed: %d - %s\n", 
                   httpResponseCode, 
                   http.errorToString(httpResponseCode).c_str());
      retryCount++;
      delay(2000);
    }
  }
  
  // تحرير الذاكرة
  free(full_payload);
  
  if (httpResponseCode > 0) {
    Serial.printf("✅ Response Code: %d\n", httpResponseCode);
    Serial.printf("📄 Response: %s\n", response.c_str());
    processServerResponse(response);
    http.end();
    return true;
  } else {
    Serial.printf("❌ All attempts failed: %d\n", httpResponseCode);
    http.end();
    return false;
  }
}

void processServerResponse(String response) {
  Serial.println("📊 Processing Response...");
  
  // البحث عن JSON في ال response
  int jsonStart = response.indexOf('{');
  int jsonEnd = response.lastIndexOf('}');
  
  if (jsonStart != -1 && jsonEnd != -1) {
    String jsonResponse = response.substring(jsonStart, jsonEnd + 1);
    
    if (jsonResponse.indexOf("stairs") != -1) {
      Serial.println("⚠ Warning! Stairs Detected");
      triggerAlert();
    } else if (jsonResponse.indexOf("normal") != -1) {
      Serial.println("✅ Safe - No Stairs");
      clearAlert();
    } else {
      Serial.println("📋 Server Response: " + jsonResponse);
    }
  } else {
    Serial.println("📋 Raw Response: " + response);
  }
}

void triggerAlert() {
  Serial.println("🔴 Alert Active!");
  // يمكن إضافة LED أو بيزر هنا
  for (int i = 0; i < 3; i++) {
    // digitalWrite(LED_BUILTIN, HIGH);
    delay(200);
    // digitalWrite(LED_BUILTIN, LOW);
    delay(200);
  }
}

void clearAlert() {
  Serial.println("🟢 No Alert");
  // digitalWrite(LED_BUILTIN, LOW);
}


// ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// #include "esp_camera.h"
// #include <WiFi.h>
// #include <HTTPClient.h>

// // إعدادات الكاميرا
// #define PWDN_GPIO_NUM     32
// #define RESET_GPIO_NUM    -1
// #define XCLK_GPIO_NUM      0
// #define SIOD_GPIO_NUM     26
// #define SIOC_GPIO_NUM     27
// #define Y9_GPIO_NUM       35
// #define Y8_GPIO_NUM       34
// #define Y7_GPIO_NUM       39
// #define Y6_GPIO_NUM       36
// #define Y5_GPIO_NUM       21
// #define Y4_GPIO_NUM       19
// #define Y3_GPIO_NUM       18
// #define Y2_GPIO_NUM        5
// #define VSYNC_GPIO_NUM    25
// #define HREF_GPIO_NUM     23
// #define PCLK_GPIO_NUM     22

// // WiFi
// // const char *ssid = "Omnia";
// // const char *password = "Laila17112023";
// // const char* serverURL = "http://10.210.100.138:8000";

// const char *ssid = "Amira";
// const char *password = "3baf2e1000a5";
// const char* serverURL = "http://10.88.172.138:8000";

// unsigned long lastCaptureTime = 0;
// const unsigned long CAPTURE_INTERVAL = 5000;

// void setup() {

//   Serial.begin(115200);
//   Serial.setDebugOutput(true);
//   Serial.println();

//   delay(2000);

//   Serial.println("🚀 Starting ESP32 Camera System");

//   if (!setupCamera()) {
//     Serial.println("❌ Camera Setup Failed!");
//   }

//   if (!connectWiFi()) {
//     Serial.println("❌ WiFi Failed");
//     while(true) delay(1000);
//   }

//   Serial.println("✅ System Ready");
// }

// bool setupCamera() {

//   WiFi.mode(WIFI_OFF);
//   delay(200);

//   camera_config_t config;

//   config.ledc_channel = LEDC_CHANNEL_0;
//   config.ledc_timer   = LEDC_TIMER_0;

//   config.pin_d0 = Y2_GPIO_NUM;
//   config.pin_d1 = Y3_GPIO_NUM;
//   config.pin_d2 = Y4_GPIO_NUM;
//   config.pin_d3 = Y5_GPIO_NUM;
//   config.pin_d4 = Y6_GPIO_NUM;
//   config.pin_d5 = Y7_GPIO_NUM;
//   config.pin_d6 = Y8_GPIO_NUM;
//   config.pin_d7 = Y9_GPIO_NUM;

//   config.pin_xclk = XCLK_GPIO_NUM;
//   config.pin_pclk = PCLK_GPIO_NUM;
//   config.pin_vsync = VSYNC_GPIO_NUM;
//   config.pin_href  = HREF_GPIO_NUM;

//   config.pin_sccb_sda = SIOD_GPIO_NUM;
//   config.pin_sccb_scl = SIOC_GPIO_NUM;

//   config.pin_pwdn  = PWDN_GPIO_NUM;
//   config.pin_reset = RESET_GPIO_NUM;

//   config.xclk_freq_hz = 2000000;

//   config.pixel_format = PIXFORMAT_RGB565;

//   // ✅ مهم جداً — يجبر الكاميرا تلتقط صورة جديدة
//   config.frame_size = FRAMESIZE_QQVGA;
//   config.fb_count = 1;
//   config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
//   config.fb_location = CAMERA_FB_IN_DRAM;

//   esp_err_t err = esp_camera_init(&config);

//   if (err != ESP_OK) {
//     Serial.printf("❌ Camera init failed: %d\n", err);
//     WiFi.mode(WIFI_STA);
//     return false;
//   }

//   sensor_t *s = esp_camera_sensor_get();

//   s->set_quality(s, 10);

//   WiFi.mode(WIFI_STA);

//   Serial.println("✅ Camera Ready");

//   return true;
// }

// bool connectWiFi() {

//   WiFi.begin(ssid, password);
//   WiFi.setSleep(false);

//   Serial.print("📡 Connecting");

//   int retry = 0;

//   while(WiFi.status() != WL_CONNECTED && retry < 30) {

//     delay(500);
//     Serial.print(".");
//     retry++;
//   }

//   if(WiFi.status() == WL_CONNECTED) {

//     Serial.println();
//     Serial.println("✅ Connected");

//     Serial.println(WiFi.localIP());

//     return true;
//   }

//   return false;
// }

// void loop() {

//   if(millis() - lastCaptureTime >= CAPTURE_INTERVAL) {

//     captureAndSendImage();

//     lastCaptureTime = millis();
//   }

//   if(WiFi.status() != WL_CONNECTED) {

//     connectWiFi();
//   }

//   delay(100);
// }

// void captureAndSendImage() {

//   if(WiFi.status() != WL_CONNECTED) {

//     Serial.println("No WiFi");
//     return;
//   }

//   Serial.println("📸 Capture new image");

//   // flush old frame
//   camera_fb_t *fb_old = esp_camera_fb_get();

//   if(fb_old) {
//     esp_camera_fb_return(fb_old);
//   }

//   delay(50);

//   camera_fb_t *fb = esp_camera_fb_get();

//   if(!fb) {

//     Serial.println("Capture failed");
//     return;
//   }

//   Serial.println("Sending...");

//   sendToServerMultipart(fb->buf, fb->len, fb->width, fb->height);

//   esp_camera_fb_return(fb);
// }

// bool sendToServerMultipart(uint8_t* image_data, size_t image_size, int width, int height) {

//   HTTPClient http;

//   String url = String(serverURL) + "/predict-binary";

//   http.begin(url);

//   String boundary = "ESP32";

//   http.addHeader("Content-Type", "multipart/form-data; boundary=" + boundary);

//   String head =
//   "--ESP32\r\n"
//   "Content-Disposition: form-data; name=\"image_data\"; filename=\"img.bin\"\r\n"
//   "Content-Type: application/octet-stream\r\n\r\n";

//   String tail =
//   "\r\n--ESP32\r\n"
//   "Content-Disposition: form-data; name=\"width\"\r\n\r\n" + String(width) +
//   "\r\n--ESP32\r\n"
//   "Content-Disposition: form-data; name=\"height\"\r\n\r\n" + String(height) +
//   "\r\n--ESP32--\r\n";

//   int total = head.length() + image_size + tail.length();

//   uint8_t *payload = (uint8_t*) malloc(total);

//   memcpy(payload, head.c_str(), head.length());
//   memcpy(payload + head.length(), image_data, image_size);
//   memcpy(payload + head.length() + image_size, tail.c_str(), tail.length());

//   int code = http.POST(payload, total);

//   free(payload);

//   if(code > 0) {

//     String res = http.getString();

//     Serial.println(res);

//     processServerResponse(res);

//   } else {

//     Serial.println("Send failed");
//   }

//   http.end();

//   return code > 0;
// }

// void processServerResponse(String response) {

//   if(response.indexOf("stairs") != -1) {

//     Serial.println("⚠ STAIRS DETECTED");

//     triggerAlert();
//   }
//   else if(response.indexOf("normal") != -1) {

//     Serial.println("SAFE");

//     clearAlert();
//   }
// }

// void triggerAlert() {

//   Serial.println("ALERT");
// }

// void clearAlert() {

//   Serial.println("CLEAR");
// }
