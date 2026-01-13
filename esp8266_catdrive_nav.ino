/*
 * ESP8266 ST7789 - CatDrive Navigation Display
 * Adapted from: github.com/maisonsmd/esp32-google-maps-oled-non-ble
 * 
 * PERBEDAAN: Menggunakan WiFi Serial (TCP) sebagai pengganti Bluetooth Serial
 * karena ESP8266 tidak memiliki Bluetooth.
 * 
 * Board: ABrobot ESP8266 1.14" TFT (135x240)
 * 
 * CARA KERJA:
 * 1. ESP8266 connect ke WiFi dan start TCP Server (port 9600)
 * 2. Android app connect ke TCP server
 * 3. Android app kirim JSON via TCP (sama format dengan Bluetooth)
 * 4. ESP8266 parse JSON dan tampilkan di layar
 * 
 * JSON FORMAT (dari Android):
 * {"navigation":{"next_road":"Jl. Sudirman","next_road_sub":"ke Bundaran HI",
 *   "next_road_distance":"500m","eta":"15:30","ete":"10 min","distance":"5 km",
 *   "icon":"BASE64_ENCODED_32x32_BITMAP"}}
 * {"speed":45}
 * {"preferences":{"display_backlight":true,"speed_limit":60}}
 */

#include <ESP8266WiFi.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include <base64.hpp>

// ===== WIFI CONFIG =====
const char* ssid = "WIFI_NAME";
const char* password = "WIFI_PASSWORD";
const int TCP_PORT = 9600;

// ===== ABrobot Pinout =====
#define TFT_CS    15
#define TFT_DC    16
#define TFT_RST   5
#define TFT_BL    4

// ===== Screen =====
#define SCREEN_WIDTH  135
#define SCREEN_HEIGHT 240

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
WiFiServer tcpServer(TCP_PORT);
WiFiClient tcpClient;

// ===== Colors =====
#define BG_COLOR      0x0000  // Black
#define BG_NAV        0x1082  // Dark blue
#define TEXT_WHITE    0xFFFF
#define TEXT_DIM      0x7BEF
#define ACCENT_CYAN   0x07FF
#define ACCENT_GREEN  0x07E0
#define ACCENT_RED    0xF800
#define ACCENT_YELLOW 0xFFE0

// ===== Navigation Data =====
struct NavigationData {
  String nextRoad = "";
  String nextRoadSub = "";
  String distance = "";
  String eta = "";
  String ete = "";
  String totalDistance = "";
  uint8_t iconBitmap[128];  // 32x32 monochrome = 128 bytes
  bool hasIcon = false;
} navData;

struct SpeedData {
  int speed = -1;
} speedData;

struct Preferences {
  bool backlight = true;
  int speedLimit = 60;
} prefs;

// ===== Timing =====
uint32_t lastNavReceived = 0;
uint32_t lastSpeedReceived = 0;
const uint32_t DATA_TIMEOUT = 30000;

// ===== Buffer =====
String jsonBuffer = "";
StaticJsonDocument<2048> jsonDoc;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== CatDrive ESP8266 ===");
  
  // Init display
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  pinMode(TFT_DC, OUTPUT);
  
  tft.init(SCREEN_WIDTH, SCREEN_HEIGHT);
  tft.setRotation(0);
  tft.invertDisplay(true);
  
  // Splash
  drawSplash();
  delay(1500);
  
  // Connect WiFi
  connectWiFi();
  
  // Start TCP Server
  tcpServer.begin();
  Serial.print("TCP Server started on port ");
  Serial.println(TCP_PORT);
  
  // Draw waiting screen
  drawWaitingScreen();
}

void drawSplash() {
  tft.fillScreen(BG_COLOR);
  
  // Cat icon (simplified)
  int cx = 67, cy = 80;
  // Cat ears
  tft.fillTriangle(cx-25, cy-10, cx-15, cy-35, cx-5, cy-10, TEXT_WHITE);
  tft.fillTriangle(cx+25, cy-10, cx+15, cy-35, cx+5, cy-10, TEXT_WHITE);
  // Cat face
  tft.fillCircle(cx, cy, 25, TEXT_WHITE);
  // Eyes
  tft.fillCircle(cx-10, cy-5, 4, BG_COLOR);
  tft.fillCircle(cx+10, cy-5, 4, BG_COLOR);
  // Nose
  tft.fillTriangle(cx, cy+5, cx-4, cy+10, cx+4, cy+10, BG_COLOR);
  
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(20, 130);
  tft.print("CatDrive");
  
  tft.setTextColor(ACCENT_CYAN);
  tft.setTextSize(1);
  tft.setCursor(30, 160);
  tft.print("ESP8266 WiFi");
}

void connectWiFi() {
  tft.fillRect(0, 180, 135, 40, BG_COLOR);
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(10, 190);
  tft.print("WiFi: ");
  tft.print(ssid);
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    tft.fillCircle(20 + (attempts % 10) * 10, 210, 2, ACCENT_CYAN);
    attempts++;
  }
  
  tft.fillRect(0, 180, 135, 60, BG_COLOR);
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    tft.setTextColor(ACCENT_GREEN);
    tft.setCursor(30, 190);
    tft.print("Connected!");
    tft.setTextColor(ACCENT_CYAN);
    tft.setCursor(15, 210);
    tft.print(WiFi.localIP());
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    delay(2000);
  } else {
    tft.setTextColor(ACCENT_RED);
    tft.setCursor(30, 190);
    tft.print("WiFi Failed");
  }
}

void drawWaitingScreen() {
  tft.fillScreen(BG_COLOR);
  
  // Cat icon small
  int cx = 67, cy = 60;
  tft.fillTriangle(cx-15, cy-5, cx-8, cy-20, cx-2, cy-5, TEXT_DIM);
  tft.fillTriangle(cx+15, cy-5, cx+8, cy-20, cx+2, cy-5, TEXT_DIM);
  tft.fillCircle(cx, cy, 15, TEXT_DIM);
  tft.fillCircle(cx-6, cy-3, 2, BG_COLOR);
  tft.fillCircle(cx+6, cy-3, 2, BG_COLOR);
  
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(1);
  tft.setCursor(30, 95);
  tft.print("CatDrive");
  
  tft.setTextColor(TEXT_DIM);
  tft.setCursor(15, 120);
  tft.print("Waiting for app...");
  
  // Connection info
  tft.drawRect(5, 145, 125, 60, TEXT_DIM);
  tft.setTextColor(ACCENT_CYAN);
  tft.setCursor(10, 155);
  tft.print("Connect to:");
  tft.setTextColor(TEXT_WHITE);
  tft.setCursor(10, 170);
  tft.print(WiFi.localIP());
  tft.setCursor(10, 185);
  tft.print("Port: ");
  tft.print(TCP_PORT);
  
  // Status
  tft.setTextColor(tcpClient.connected() ? ACCENT_GREEN : ACCENT_RED);
  tft.fillCircle(120, 220, 5, tcpClient.connected() ? ACCENT_GREEN : ACCENT_RED);
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(10, 217);
  tft.print(tcpClient.connected() ? "Connected" : "Disconnected");
}

void drawNavigationScreen() {
  tft.fillScreen(BG_NAV);
  
  // Top section: Icon + Distance + ETA
  
  // Direction icon (32x32)
  if (navData.hasIcon) {
    drawMonochromeBitmap(5, 5, navData.iconBitmap, 32, 32, TEXT_WHITE);
  } else {
    // Default arrow
    tft.fillTriangle(21, 5, 5, 30, 37, 30, TEXT_WHITE);
  }
  
  // Divider
  tft.drawFastVLine(42, 0, 40, TEXT_DIM);
  
  // Distance to next turn
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(47, 5);
  String distStr = navData.distance;
  if (distStr.length() > 6) distStr = distStr.substring(0, 6);
  tft.print(distStr);
  
  // ETA info
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  String etaInfo = navData.ete;
  if (!navData.totalDistance.isEmpty()) {
    etaInfo += " - " + navData.totalDistance;
  }
  if (etaInfo.length() > 15) etaInfo = etaInfo.substring(0, 15);
  tft.setCursor(47, 25);
  tft.print(etaInfo);
  
  // Horizontal divider
  tft.drawFastHLine(0, 42, SCREEN_WIDTH, TEXT_DIM);
  
  // Road name section
  tft.fillRect(0, 43, SCREEN_WIDTH, 50, 0x0841);
  
  // Next road (main)
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(2);
  String road = navData.nextRoad;
  if (road.length() > 10) road = road.substring(0, 10);
  int roadX = (SCREEN_WIDTH - road.length() * 12) / 2;
  tft.setCursor(roadX > 5 ? roadX : 5, 48);
  tft.print(road);
  
  // Sub road
  if (!navData.nextRoadSub.isEmpty()) {
    tft.setTextColor(TEXT_DIM);
    tft.setTextSize(1);
    String subRoad = navData.nextRoadSub;
    if (subRoad.length() > 20) subRoad = subRoad.substring(0, 20);
    int subX = (SCREEN_WIDTH - subRoad.length() * 6) / 2;
    tft.setCursor(subX > 5 ? subX : 5, 72);
    tft.print(subRoad);
  }
  
  // Speed section (bottom)
  tft.fillRect(0, 100, SCREEN_WIDTH, 40, BG_COLOR);
  
  // Speed
  tft.setTextColor(speedData.speed >= prefs.speedLimit ? ACCENT_RED : ACCENT_GREEN);
  tft.setTextSize(3);
  String speedStr = String(speedData.speed >= 0 ? speedData.speed : 0);
  tft.setCursor(10, 105);
  tft.print(speedStr);
  
  // km/h label
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(10 + speedStr.length() * 18 + 5, 120);
  tft.print("km/h");
  
  // ETA time
  if (!navData.eta.isEmpty()) {
    tft.setTextColor(ACCENT_YELLOW);
    tft.setTextSize(2);
    tft.setCursor(80, 110);
    tft.print(navData.eta);
  }
  
  // Connection status
  tft.setTextColor(tcpClient.connected() ? ACCENT_GREEN : ACCENT_RED);
  tft.fillCircle(125, 10, 3, tcpClient.connected() ? ACCENT_GREEN : ACCENT_RED);
}

void drawMonochromeBitmap(int x, int y, uint8_t* bitmap, int w, int h, uint16_t color) {
  for (int j = 0; j < h; j++) {
    for (int i = 0; i < w; i++) {
      int byteIndex = (j * w + i) / 8;
      int bitIndex = 7 - ((j * w + i) % 8);
      if (bitmap[byteIndex] & (1 << bitIndex)) {
        tft.drawPixel(x + i, y + j, color);
      }
    }
  }
}

void parseJson(const String& jsonStr) {
  Serial.println("Parsing: " + jsonStr);
  
  DeserializationError error = deserializeJson(jsonDoc, jsonStr);
  
  if (error) {
    Serial.print("JSON Error: ");
    Serial.println(error.c_str());
    return;
  }
  
  // Parse preferences
  if (jsonDoc.containsKey("preferences")) {
    JsonObject pref = jsonDoc["preferences"];
    prefs.backlight = pref["display_backlight"] | true;
    prefs.speedLimit = pref["speed_limit"] | 60;
    
    digitalWrite(TFT_BL, prefs.backlight ? HIGH : LOW);
    Serial.println("Preferences updated");
  }
  
  // Parse navigation
  if (jsonDoc.containsKey("navigation")) {
    lastNavReceived = millis();
    JsonObject nav = jsonDoc["navigation"];
    
    navData.nextRoad = nav["next_road"] | "";
    navData.nextRoadSub = nav["next_road_sub"] | "";
    navData.distance = nav["next_road_distance"] | "";
    navData.eta = nav["eta"] | "";
    navData.ete = nav["ete"] | "";
    navData.totalDistance = nav["distance"] | "";
    
    // Decode icon if present
    if (nav.containsKey("icon")) {
      String iconB64 = nav["icon"];
      if (!iconB64.isEmpty()) {
        unsigned char buffer[256];
        memcpy(buffer, iconB64.c_str(), iconB64.length());
        int len = decode_base64(buffer, iconB64.length(), navData.iconBitmap);
        navData.hasIcon = (len > 0);
        Serial.print("Icon decoded: ");
        Serial.println(len);
      }
    }
    
    Serial.println("Navigation updated: " + navData.nextRoad);
  }
  
  // Parse speed
  if (jsonDoc.containsKey("speed")) {
    lastSpeedReceived = millis();
    speedData.speed = jsonDoc["speed"] | 0;
    Serial.print("Speed: ");
    Serial.println(speedData.speed);
  }
}

bool hasData() {
  return !navData.nextRoad.isEmpty() || speedData.speed >= 0;
}

void loop() {
  // Check for new client
  if (!tcpClient.connected()) {
    tcpClient = tcpServer.available();
    if (tcpClient) {
      Serial.println("Client connected!");
    }
  }
  
  // Read data from client
  if (tcpClient.connected()) {
    while (tcpClient.available()) {
      char c = tcpClient.read();
      if (c == '\n' || c == '\r') {
        if (jsonBuffer.length() > 0) {
          parseJson(jsonBuffer);
          jsonBuffer = "";
        }
      } else {
        jsonBuffer += c;
      }
    }
  }
  
  // Timeout checks
  if (millis() > lastNavReceived + DATA_TIMEOUT) {
    navData.nextRoad = "";
    navData.nextRoadSub = "";
    navData.distance = "";
    navData.hasIcon = false;
  }
  if (millis() > lastSpeedReceived + DATA_TIMEOUT) {
    speedData.speed = -1;
  }
  
  // Update display
  static uint32_t lastDraw = 0;
  if (millis() - lastDraw > 100) {
    lastDraw = millis();
    
    if (hasData()) {
      drawNavigationScreen();
    } else {
      static bool wasWaiting = true;
      if (!wasWaiting || millis() % 5000 < 100) {
        drawWaitingScreen();
        wasWaiting = true;
      }
    }
  }
  
  yield();
}
