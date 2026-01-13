/*
 * ESP8266 CatDrive Navigation - Enhanced Display
 * 
 * Tampilan yang lebih bagus dengan:
 * - Direction arrows sesuai arah (kiri/kanan/lurus/putar balik/tujuan)
 * - Warna sesuai arah
 * - ETA display
 * - Layout yang modern
 */

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

// ===== GANTI DENGAN HOTSPOT HP ANDA =====
const char* ssid = "HOTSPOT_NAME";
const char* password = "HOTSPOT_PASS";

// Pinout ABrobot
#define TFT_CS    15
#define TFT_DC    16
#define TFT_RST   5
#define TFT_BL    4

#define SCREEN_WIDTH  135
#define SCREEN_HEIGHT 240

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
ESP8266WebServer server(80);

// Colors - Modern palette
#define BG_DARK       0x0000  // Black
#define BG_CARD       0x1082  // Dark blue-gray
#define BG_NAV        0x1863  // Darker nav area
#define TEXT_WHITE    0xFFFF
#define TEXT_DIM      0x7BEF
#define ACCENT_CYAN   0x07FF  // Cyan for turns
#define ACCENT_GREEN  0x07E0  // Green for destination/speed ok
#define ACCENT_RED    0xF800  // Red for warnings
#define ACCENT_YELLOW 0xFFE0  // Yellow for u-turn
#define ACCENT_ORANGE 0xFD20  // Orange

// Direction enum
enum Direction {
  DIR_STRAIGHT,
  DIR_LEFT,
  DIR_RIGHT,
  DIR_UTURN,
  DIR_DESTINATION,
  DIR_ROUNDABOUT
};

// Navigation Data
String navRoad = "";
String navDistance = "";
String navETA = "";
Direction navDirection = DIR_STRAIGHT;
int navSpeed = 0;
String myIP = "";

void setup() {
  Serial.begin(115200);
  delay(500);
  
  // Display
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  pinMode(TFT_DC, OUTPUT);
  
  tft.init(SCREEN_WIDTH, SCREEN_HEIGHT);
  tft.setRotation(0);
  tft.invertDisplay(true);
  
  // Splash screen
  drawSplash();
  
  // Connect WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  
  int dots = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    tft.fillRect(20, 145, 100, 10, BG_DARK);
    tft.setCursor(20, 145);
    tft.print("Connecting");
    for (int i = 0; i < dots; i++) tft.print(".");
    dots = (dots + 1) % 4;
    Serial.print(".");
  }
  
  myIP = WiFi.localIP().toString();
  Serial.println("\nConnected! IP: " + myIP);
  
  // Web server
  server.on("/", HTTP_GET, handleRoot);
  server.on("/nav", HTTP_POST, handleNav);
  server.on("/nav", HTTP_GET, handleNavGet);
  server.on("/demo", HTTP_GET, handleDemo);
  server.begin();
  
  drawWaitingScreen();
}

void drawSplash() {
  tft.fillScreen(BG_DARK);
  
  // Logo circle
  tft.fillCircle(67, 70, 35, ACCENT_CYAN);
  tft.fillCircle(67, 70, 28, BG_DARK);
  
  // Car icon (simplified)
  tft.fillRoundRect(52, 60, 30, 20, 4, TEXT_WHITE);
  tft.fillRect(57, 55, 20, 8, TEXT_WHITE);
  
  // Title
  tft.setTextColor(ACCENT_CYAN);
  tft.setTextSize(2);
  tft.setCursor(18, 120);
  tft.print("CatDrive");
  
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(35, 145);
  tft.print("Navigation");
}

void drawWaitingScreen() {
  tft.fillScreen(BG_DARK);
  
  // Header
  tft.fillRect(0, 0, SCREEN_WIDTH, 40, BG_CARD);
  tft.setTextColor(ACCENT_CYAN);
  tft.setTextSize(2);
  tft.setCursor(10, 12);
  tft.print("CatDrive");
  
  // Status indicator
  tft.fillCircle(120, 20, 6, ACCENT_GREEN);
  
  // IP Box
  tft.drawRoundRect(10, 55, 115, 55, 8, ACCENT_GREEN);
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(1);
  tft.setCursor(20, 65);
  tft.print("IP Address:");
  
  tft.setTextColor(ACCENT_CYAN);
  tft.setTextSize(1);
  tft.setCursor(15, 85);
  tft.print(myIP);
  
  // Instructions
  tft.setTextColor(TEXT_DIM);
  tft.setCursor(10, 125);
  tft.print("1. Open CatDrive app");
  tft.setCursor(10, 140);
  tft.print("2. Enter IP above");
  tft.setCursor(10, 155);
  tft.print("3. Tap Start");
  tft.setCursor(10, 170);
  tft.print("4. Open Google Maps");
  
  // Footer
  tft.setCursor(25, 220);
  tft.print("Waiting for data...");
}

void handleRoot() {
  String html = F("<!DOCTYPE html><html><head>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<style>"
    "body{background:#111;color:#fff;font-family:Arial;padding:15px}"
    "input,button{width:100%;padding:12px;margin:5px 0;border:none;border-radius:8px;font-size:16px}"
    ".btn{background:#00d4ff;color:#000}"
    ".demo{background:#e94560;color:#fff}"
    "</style></head><body>"
    "<h2>CatDrive Nav</h2>"
    "<input id='r' placeholder='Road'>"
    "<input id='d' placeholder='Distance'>"
    "<input id='e' placeholder='ETA (5 min)'>"
    "<input id='s' type='number' value='40'>"
    "<button class='btn' onclick='send()'>Send</button>"
    "<button class='demo' onclick='location.href=\"/demo\"'>Demo</button>"
    "<script>"
    "function send(){"
    "var r=document.getElementById('r').value;"
    "var d=document.getElementById('d').value;"
    "var e=document.getElementById('e').value;"
    "var s=document.getElementById('s').value;"
    "fetch('/nav?road='+encodeURIComponent(r)+'&dist='+encodeURIComponent(d)+'&eta='+encodeURIComponent(e)+'&speed='+s)"
    ".then(function(){alert('Sent!')})}"
    "</script></body></html>");
  server.send(200, "text/html", html);
}

void handleNavGet() {
  if (server.hasArg("road")) navRoad = server.arg("road");
  if (server.hasArg("dist")) navDistance = server.arg("dist");
  if (server.hasArg("distance")) navDistance = server.arg("distance");
  if (server.hasArg("eta")) navETA = server.arg("eta");
  if (server.hasArg("speed")) navSpeed = server.arg("speed").toInt();
  
  cleanData();
  detectDirection();
  
  Serial.println("GET: " + navRoad + " | " + navDistance + " | " + navETA);
  drawNavigation();
  server.send(200, "text/plain", "OK");
}

void handleNav() {
  String body = server.arg("plain");
  Serial.println("POST: " + body);
  
  StaticJsonDocument<512> doc;
  DeserializationError err = deserializeJson(doc, body);
  
  if (!err) {
    if (doc.containsKey("navigation")) {
      JsonObject nav = doc["navigation"];
      navRoad = nav["next_road"] | "";
      navDistance = nav["next_road_distance"] | "";
      navETA = nav["eta"] | "";
    }
    if (doc.containsKey("speed")) {
      navSpeed = doc["speed"] | 0;
    }
  }
  
  cleanData();
  detectDirection();
  drawNavigation();
  server.send(200, "text/plain", "OK");
}

void cleanData() {
  // Remove MacroDroid placeholders
  if (navRoad.startsWith("[")) navRoad = "";
  if (navDistance.startsWith("[")) navDistance = "";
  
  // URL decode
  navRoad.replace("%20", " ");
  navRoad.replace("+", " ");
  navDistance.replace("%20", " ");
}

void detectDirection() {
  String lower = navRoad;
  lower.toLowerCase();
  
  if (lower.indexOf("kiri") >= 0 || lower.indexOf("left") >= 0) {
    navDirection = DIR_LEFT;
  } else if (lower.indexOf("kanan") >= 0 || lower.indexOf("right") >= 0) {
    navDirection = DIR_RIGHT;
  } else if (lower.indexOf("putar") >= 0 || lower.indexOf("balik") >= 0 || lower.indexOf("u-turn") >= 0) {
    navDirection = DIR_UTURN;
  } else if (lower.indexOf("tiba") >= 0 || lower.indexOf("sampai") >= 0 || lower.indexOf("tujuan") >= 0 || lower.indexOf("destination") >= 0) {
    navDirection = DIR_DESTINATION;
  } else if (lower.indexOf("bundaran") >= 0 || lower.indexOf("roundabout") >= 0) {
    navDirection = DIR_ROUNDABOUT;
  } else {
    navDirection = DIR_STRAIGHT;
  }
}

void handleDemo() {
  String roads[] = {"Jl. Soekarno", "Belok Kanan", "Jl. Sudirman", "Belok Kiri", "Putar Balik", "Sampai Tujuan"};
  String dists[] = {"500m", "200m", "1.2km", "100m", "50m", "Tiba"};
  String etas[] = {"8 min", "6 min", "4 min", "3 min", "1 min", "0 min"};
  
  for (int i = 0; i < 6; i++) {
    navRoad = roads[i];
    navDistance = dists[i];
    navETA = etas[i];
    navSpeed = 30 + random(0, 25);
    detectDirection();
    drawNavigation();
    delay(2500);
    server.handleClient();
    yield();
  }
  server.send(200, "text/plain", "Demo selesai!");
}

void drawNavigation() {
  tft.fillScreen(BG_DARK);
  
  // === HEADER BAR ===
  uint16_t headerColor = getDirectionColor();
  tft.fillRect(0, 0, SCREEN_WIDTH, 8, headerColor);
  
  // === ETA Badge (top right) ===
  if (navETA.length() > 0) {
    tft.fillRoundRect(75, 15, 55, 20, 4, ACCENT_CYAN);
    tft.setTextColor(BG_DARK);
    tft.setTextSize(1);
    tft.setCursor(80, 22);
    tft.print(navETA.length() > 7 ? navETA.substring(0, 7) : navETA);
  }
  
  // === DIRECTION ARROW with circle background ===
  drawDirectionArrow(45, 55);
  
  // === DISTANCE (big text) ===
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(2);
  String dist = navDistance.length() > 6 ? navDistance.substring(0, 6) : navDistance;
  if (dist.length() == 0) dist = "---";
  
  // Center the distance text
  int distX = (SCREEN_WIDTH - dist.length() * 12) / 2;
  tft.setCursor(distX > 10 ? distX : 10, 95);
  tft.print(dist);
  
  // === ROAD NAME CARD ===
  tft.fillRoundRect(5, 120, 125, 45, 6, BG_CARD);
  tft.setTextColor(TEXT_WHITE);
  
  String road = navRoad;
  if (road.length() == 0) road = "Menunggu...";
  
  if (road.length() <= 10) {
    tft.setTextSize(2);
    int x = (SCREEN_WIDTH - road.length() * 12) / 2;
    tft.setCursor(x > 10 ? x : 10, 135);
  } else {
    tft.setTextSize(1);
    if (road.length() > 18) road = road.substring(0, 18);
    int x = (SCREEN_WIDTH - road.length() * 6) / 2;
    tft.setCursor(x > 10 ? x : 10, 138);
  }
  tft.print(road);
  
  // === SPEED SECTION ===
  tft.fillRect(0, 175, SCREEN_WIDTH, 45, BG_CARD);
  
  // Speed value
  bool overspeed = navSpeed > 60;
  tft.setTextColor(overspeed ? ACCENT_RED : ACCENT_GREEN);
  tft.setTextSize(3);
  String speedStr = String(navSpeed);
  tft.setCursor(25, 185);
  tft.print(speedStr);
  
  // km/h label
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(25 + speedStr.length() * 18 + 5, 200);
  tft.print("km/h");
  
  // Speed limit circle if overspeed
  if (overspeed) {
    tft.fillCircle(110, 197, 14, ACCENT_RED);
    tft.fillCircle(110, 197, 10, TEXT_WHITE);
    tft.setTextColor(ACCENT_RED);
    tft.setTextSize(1);
    tft.setCursor(103, 194);
    tft.print("60");
  }
  
  // === FOOTER ===
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(35, 228);
  tft.print(myIP);
}

uint16_t getDirectionColor() {
  switch (navDirection) {
    case DIR_LEFT:
    case DIR_RIGHT:
      return ACCENT_CYAN;
    case DIR_UTURN:
      return ACCENT_YELLOW;
    case DIR_DESTINATION:
      return ACCENT_GREEN;
    case DIR_ROUNDABOUT:
      return ACCENT_ORANGE;
    default:
      return TEXT_WHITE;
  }
}

void drawDirectionArrow(int cx, int cy) {
  uint16_t color = getDirectionColor();
  int r = 30;
  
  // Draw circular background
  tft.fillCircle(cx, cy, r, color);
  tft.fillCircle(cx, cy, r - 4, BG_DARK);
  
  // Draw arrow based on direction
  switch (navDirection) {
    case DIR_LEFT:
      // Left arrow
      tft.fillTriangle(cx - 15, cy, cx + 5, cy - 12, cx + 5, cy + 12, color);
      tft.fillRect(cx + 5, cy - 4, 12, 8, color);
      break;
      
    case DIR_RIGHT:
      // Right arrow
      tft.fillTriangle(cx + 15, cy, cx - 5, cy - 12, cx - 5, cy + 12, color);
      tft.fillRect(cx - 17, cy - 4, 12, 8, color);
      break;
      
    case DIR_UTURN:
      // U-turn arrow
      tft.drawCircle(cx + 5, cy - 5, 10, color);
      tft.drawCircle(cx + 5, cy - 5, 9, color);
      tft.fillRect(cx + 5, cy - 15, 15, 10, BG_DARK);
      tft.fillRect(cx + 12, cy - 5, 5, 18, color);
      tft.fillTriangle(cx + 15, cy + 15, cx + 7, cy + 5, cx + 23, cy + 5, color);
      break;
      
    case DIR_DESTINATION:
      // Flag icon
      tft.fillRect(cx - 3, cy - 15, 4, 30, color);
      tft.fillTriangle(cx + 1, cy - 15, cx + 1, cy - 2, cx + 15, cy - 8, color);
      break;
      
    case DIR_ROUNDABOUT:
      // Roundabout (circular arrow)
      tft.drawCircle(cx, cy, 12, color);
      tft.drawCircle(cx, cy, 11, color);
      tft.fillTriangle(cx + 12, cy - 5, cx + 5, cy - 10, cx + 5, cy, color);
      break;
      
    default:
      // Straight arrow (up)
      tft.fillTriangle(cx, cy - 18, cx - 12, cy, cx + 12, cy, color);
      tft.fillRect(cx - 5, cy, 10, 15, color);
      break;
  }
}

void loop() {
  server.handleClient();
  
  // WiFi check
  static uint32_t lastCheck = 0;
  if (millis() - lastCheck > 5000) {
    lastCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      tft.fillScreen(ACCENT_RED);
      tft.setTextColor(TEXT_WHITE);
      tft.setTextSize(2);
      tft.setCursor(20, 100);
      tft.print("WiFi Lost");
      delay(2000);
      ESP.restart();
    }
  }
  
  yield();
}
