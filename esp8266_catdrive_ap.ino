/*
 * ESP8266 ST7789 - CatDrive Navigation (Access Point Mode)
 * 
 * MODE: ESP8266 sebagai WiFi Hotspot sendiri
 * HP connect ke hotspot ESP8266 → kirim data navigasi
 * 
 * KEUNTUNGAN:
 * - Tidak perlu router/WiFi luar
 * - Bisa dipakai di mana saja (di jalan)
 * - HP connect langsung ke ESP8266
 * 
 * CARA PAKAI:
 * 1. Upload sketch ini
 * 2. Di HP, connect ke WiFi "CatDrive-Nav"
 * 3. MacroDroid kirim ke http://192.168.4.1:9600
 */

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

// ===== ACCESS POINT CONFIG =====
const char* ap_ssid = "CatDrive-Nav";
const char* ap_password = "catdrive123";  // min 8 karakter
const int TCP_PORT = 9600;
IPAddress ap_ip(192, 168, 4, 1);

// ===== ABrobot Pinout =====
#define TFT_CS    15
#define TFT_DC    16
#define TFT_RST   5
#define TFT_BL    4

#define SCREEN_WIDTH  135
#define SCREEN_HEIGHT 240

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
WiFiServer tcpServer(TCP_PORT);
WiFiClient tcpClient;

// Colors
#define BG_COLOR      0x0000
#define BG_NAV        0x1082
#define TEXT_WHITE    0xFFFF
#define TEXT_DIM      0x7BEF
#define ACCENT_CYAN   0x07FF
#define ACCENT_GREEN  0x07E0
#define ACCENT_RED    0xF800
#define ACCENT_YELLOW 0xFFE0

// Navigation Data
String navRoad = "";
String navDistance = "";
String navETA = "";
int navSpeed = -1;
int speedLimit = 60;
uint32_t lastUpdate = 0;

String jsonBuffer = "";
StaticJsonDocument<1024> jsonDoc;

void setup() {
  Serial.begin(115200);
  delay(500);
  
  Serial.println("\n=== CatDrive AP Mode ===");
  
  // Display init
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  pinMode(TFT_DC, OUTPUT);
  
  tft.init(SCREEN_WIDTH, SCREEN_HEIGHT);
  tft.setRotation(0);
  tft.invertDisplay(true);
  
  // Splash
  tft.fillScreen(BG_COLOR);
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(20, 60);
  tft.print("CatDrive");
  tft.setTextSize(1);
  tft.setTextColor(ACCENT_CYAN);
  tft.setCursor(25, 90);
  tft.print("Starting AP...");
  
  // Start Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(ap_ip, ap_ip, IPAddress(255, 255, 255, 0));
  WiFi.softAP(ap_ssid, ap_password);
  
  Serial.print("AP SSID: ");
  Serial.println(ap_ssid);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
  
  // Start server
  tcpServer.begin();
  
  // Show connection info
  drawConnectionScreen();
}

void drawConnectionScreen() {
  tft.fillScreen(BG_COLOR);
  
  // Title
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.print("CatDrive");
  
  // WiFi info box
  tft.drawRect(5, 55, 125, 90, ACCENT_CYAN);
  tft.setTextColor(ACCENT_CYAN);
  tft.setTextSize(1);
  tft.setCursor(10, 45);
  tft.print("Connect HP ke WiFi:");
  
  tft.setTextColor(ACCENT_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(15, 65);
  tft.print(ap_ssid);
  
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(15, 90);
  tft.print("Pass: ");
  tft.print(ap_password);
  
  tft.setTextColor(TEXT_WHITE);
  tft.setCursor(15, 110);
  tft.print("IP: ");
  tft.print(WiFi.softAPIP());
  
  tft.setCursor(15, 125);
  tft.print("Port: ");
  tft.print(TCP_PORT);
  
  // Status
  tft.setTextColor(TEXT_DIM);
  tft.setCursor(15, 160);
  tft.print("MacroDroid URL:");
  tft.setTextColor(ACCENT_GREEN);
  tft.setCursor(10, 175);
  tft.print("http://192.168.4.1");
  tft.setCursor(10, 190);
  tft.print(":9600");
  
  // Connection status
  int clients = WiFi.softAPgetStationNum();
  tft.setTextColor(clients > 0 ? ACCENT_GREEN : ACCENT_RED);
  tft.fillCircle(120, 220, 6, clients > 0 ? ACCENT_GREEN : ACCENT_RED);
  tft.setTextSize(1);
  tft.setTextColor(TEXT_DIM);
  tft.setCursor(10, 217);
  tft.print(clients > 0 ? "HP Connected" : "Waiting...");
}

void drawNavigation() {
  tft.fillScreen(BG_NAV);
  
  // Direction arrow
  int cx = 40, cy = 50;
  tft.fillTriangle(cx, 15, cx-25, 70, cx+25, 70, TEXT_WHITE);
  tft.fillRect(cx-8, 70, 16, 30, TEXT_WHITE);
  
  // Distance
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(3);
  tft.setCursor(75, 25);
  String dist = navDistance.length() > 5 ? navDistance.substring(0,5) : navDistance;
  tft.print(dist);
  
  // Road name
  tft.fillRect(0, 105, SCREEN_WIDTH, 45, 0x0841);
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(2);
  String road = navRoad.length() > 10 ? navRoad.substring(0,10) : navRoad;
  int roadX = (SCREEN_WIDTH - road.length() * 12) / 2;
  tft.setCursor(roadX > 5 ? roadX : 5, 115);
  tft.print(road);
  
  // Speed
  tft.fillRect(0, 155, SCREEN_WIDTH, 50, BG_COLOR);
  bool overspeed = navSpeed >= speedLimit;
  tft.setTextColor(overspeed ? ACCENT_RED : ACCENT_GREEN);
  tft.setTextSize(4);
  tft.setCursor(15, 160);
  tft.print(navSpeed >= 0 ? navSpeed : 0);
  
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(80, 180);
  tft.print("km/h");
  
  // ETA
  if (navETA.length() > 0) {
    tft.setTextColor(ACCENT_YELLOW);
    tft.setTextSize(2);
    tft.setCursor(10, 210);
    tft.print("ETA ");
    tft.print(navETA);
  }
  
  // Connection indicator
  tft.fillCircle(125, 220, 4, tcpClient.connected() ? ACCENT_GREEN : ACCENT_RED);
}

void parseJson(String& json) {
  DeserializationError err = deserializeJson(jsonDoc, json);
  if (err) {
    Serial.print("JSON Error: ");
    Serial.println(err.c_str());
    return;
  }
  
  if (jsonDoc.containsKey("navigation")) {
    JsonObject nav = jsonDoc["navigation"];
    navRoad = nav["next_road"] | navRoad;
    navDistance = nav["next_road_distance"] | navDistance;
    navETA = nav["eta"] | navETA;
    lastUpdate = millis();
    Serial.println("Nav: " + navRoad + " - " + navDistance);
  }
  
  if (jsonDoc.containsKey("speed")) {
    navSpeed = jsonDoc["speed"] | 0;
    lastUpdate = millis();
  }
  
  if (jsonDoc.containsKey("preferences")) {
    speedLimit = jsonDoc["preferences"]["speed_limit"] | 60;
  }
}

void loop() {
  // Check client connection
  if (!tcpClient.connected()) {
    tcpClient = tcpServer.available();
  }
  
  // Read data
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
  
  // Timeout - clear data after 60s
  if (millis() - lastUpdate > 60000 && lastUpdate > 0) {
    navRoad = "";
    navDistance = "";
    navSpeed = -1;
    lastUpdate = 0;
  }
  
  // Update display
  static uint32_t lastDraw = 0;
  if (millis() - lastDraw > 200) {
    lastDraw = millis();
    
    if (navRoad.length() > 0 || navSpeed >= 0) {
      drawNavigation();
    } else {
      static uint32_t lastConnScreen = 0;
      if (millis() - lastConnScreen > 2000) {
        lastConnScreen = millis();
        drawConnectionScreen();
      }
    }
  }
  
  yield();
}
