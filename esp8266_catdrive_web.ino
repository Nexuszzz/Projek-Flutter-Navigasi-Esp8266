/*
 * ESP8266 ST7789 - CatDrive Navigation (Web Interface)
 * 
 * FITUR: 
 * - ESP sebagai WiFi Hotspot
 * - Web interface di browser HP untuk kontrol
 * - Bisa input navigasi dari HP tanpa app tambahan!
 * 
 * CARA PAKAI:
 * 1. Upload sketch ini
 * 2. HP connect ke WiFi "CatDrive-Nav" (pass: catdrive123)
 * 3. Buka browser HP → http://192.168.4.1
 * 4. Gunakan form untuk input/demo navigasi
 */

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

// Access Point Config
const char* ap_ssid = "CatDrive-Nav";
const char* ap_password = "catdrive123";
IPAddress ap_ip(192, 168, 4, 1);

// Pinout ABrobot
#define TFT_CS    15
#define TFT_DC    16
#define TFT_RST   5
#define TFT_BL    4

#define SCREEN_WIDTH  135
#define SCREEN_HEIGHT 240

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
ESP8266WebServer server(80);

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
int navSpeed = 0;
uint32_t lastUpdate = 0;

// HTML Web Interface
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>CatDrive</title>
  <style>
    * { box-sizing: border-box; font-family: Arial, sans-serif; }
    body { background: #1a1a2e; color: white; padding: 20px; margin: 0; }
    h1 { color: #00d4ff; text-align: center; }
    .card { background: #16213e; padding: 20px; border-radius: 15px; margin: 10px 0; }
    input, select { width: 100%; padding: 15px; margin: 8px 0; border: none; border-radius: 8px; font-size: 16px; }
    button { width: 100%; padding: 15px; margin: 8px 0; border: none; border-radius: 8px; font-size: 18px; cursor: pointer; }
    .btn-send { background: #00d4ff; color: black; }
    .btn-demo { background: #e94560; color: white; }
    .btn-clear { background: #333; color: white; }
    .status { text-align: center; padding: 10px; color: #00ff88; }
    .arrow { font-size: 60px; text-align: center; }
  </style>
</head>
<body>
  <h1>🚗 CatDrive Nav</h1>
  
  <div class="card">
    <div class="arrow">⬆️</div>
    <input type="text" id="road" placeholder="Nama Jalan (cth: Jl. Sudirman)">
    <input type="text" id="distance" placeholder="Jarak (cth: 500m)">
    <input type="text" id="eta" placeholder="ETA (cth: 15:30)">
    <input type="number" id="speed" placeholder="Kecepatan km/h" value="40">
    <select id="direction">
      <option value="straight">⬆️ Lurus</option>
      <option value="left">⬅️ Kiri</option>
      <option value="right">➡️ Kanan</option>
      <option value="uturn">↩️ Putar Balik</option>
    </select>
    <button class="btn-send" onclick="sendNav()">Kirim ke Display</button>
  </div>
  
  <div class="card">
    <button class="btn-demo" onclick="runDemo()">▶️ Jalankan Demo</button>
    <button class="btn-clear" onclick="clearDisplay()">🗑️ Clear Display</button>
  </div>
  
  <div class="status" id="status">Ready</div>
  
  <script>
    function sendNav() {
      var data = {
        navigation: {
          next_road: document.getElementById('road').value,
          next_road_distance: document.getElementById('distance').value,
          eta: document.getElementById('eta').value
        },
        speed: parseInt(document.getElementById('speed').value) || 0
      };
      fetch('/nav', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify(data)
      }).then(r => {
        document.getElementById('status').innerText = '✓ Terkirim!';
        setTimeout(() => document.getElementById('status').innerText = 'Ready', 2000);
      });
    }
    
    function runDemo() {
      document.getElementById('status').innerText = 'Running demo...';
      fetch('/demo').then(r => {
        document.getElementById('status').innerText = 'Demo selesai!';
      });
    }
    
    function clearDisplay() {
      fetch('/clear').then(r => {
        document.getElementById('status').innerText = 'Display cleared';
      });
    }
  </script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(500);
  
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
  tft.setCursor(20, 80);
  tft.print("CatDrive");
  
  // Start AP
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(ap_ip, ap_ip, IPAddress(255, 255, 255, 0));
  WiFi.softAP(ap_ssid, ap_password);
  
  // Web server routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/nav", HTTP_POST, handleNav);
  server.on("/demo", HTTP_GET, handleDemo);
  server.on("/clear", HTTP_GET, handleClear);
  server.begin();
  
  Serial.println("Web server started!");
  Serial.print("Connect to WiFi: ");
  Serial.println(ap_ssid);
  Serial.print("Open: http://");
  Serial.println(WiFi.softAPIP());
  
  drawConnectionScreen();
}

void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

void handleNav() {
  if (server.hasArg("plain")) {
    StaticJsonDocument<512> doc;
    deserializeJson(doc, server.arg("plain"));
    
    if (doc.containsKey("navigation")) {
      navRoad = doc["navigation"]["next_road"] | "";
      navDistance = doc["navigation"]["next_road_distance"] | "";
      navETA = doc["navigation"]["eta"] | "";
      lastUpdate = millis();
    }
    if (doc.containsKey("speed")) {
      navSpeed = doc["speed"] | 0;
    }
    
    drawNavigation();
  }
  server.send(200, "text/plain", "OK");
}

void handleDemo() {
  String roads[] = {"Jl. Soekarno", "Belok Kanan", "Jl. Sudirman", "Jl. Thamrin", "Tujuan"};
  String dists[] = {"500m", "200m", "1.2km", "300m", "50m"};
  
  for (int i = 0; i < 5; i++) {
    navRoad = roads[i];
    navDistance = dists[i];
    navETA = String(15 - i * 2) + " min";
    navSpeed = 30 + random(0, 25);
    drawNavigation();
    delay(2000);
    server.handleClient();
    yield();
  }
  
  server.send(200, "text/plain", "Demo done");
}

void handleClear() {
  navRoad = "";
  navDistance = "";
  navETA = "";
  navSpeed = 0;
  drawConnectionScreen();
  server.send(200, "text/plain", "Cleared");
}

void drawConnectionScreen() {
  tft.fillScreen(BG_COLOR);
  
  tft.setTextColor(ACCENT_CYAN);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.print("CatDrive");
  
  tft.drawRect(5, 55, 125, 80, ACCENT_CYAN);
  
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(1);
  tft.setCursor(10, 45);
  tft.print("Connect HP ke WiFi:");
  
  tft.setTextColor(ACCENT_YELLOW);
  tft.setTextSize(1);
  tft.setCursor(15, 65);
  tft.print(ap_ssid);
  
  tft.setTextColor(TEXT_DIM);
  tft.setCursor(15, 80);
  tft.print("Pass: ");
  tft.print(ap_password);
  
  tft.setTextColor(ACCENT_GREEN);
  tft.setCursor(15, 100);
  tft.print("Buka browser:");
  tft.setTextColor(TEXT_WHITE);
  tft.setCursor(15, 115);
  tft.print("192.168.4.1");
  
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(10, 150);
  tft.print("Clients: ");
  tft.print(WiFi.softAPgetStationNum());
}

void drawNavigation() {
  tft.fillScreen(BG_NAV);
  
  // Arrow
  int cx = 40, cy = 50;
  tft.fillTriangle(cx, 15, cx-25, 70, cx+25, 70, TEXT_WHITE);
  tft.fillRect(cx-8, 70, 16, 25, TEXT_WHITE);
  
  // Distance
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(75, 35);
  tft.print(navDistance.length() > 6 ? navDistance.substring(0,6) : navDistance);
  
  // Road
  tft.fillRect(0, 100, SCREEN_WIDTH, 40, 0x0841);
  tft.setTextColor(TEXT_WHITE);
  tft.setTextSize(2);
  String road = navRoad.length() > 10 ? navRoad.substring(0,10) : navRoad;
  tft.setCursor(10, 110);
  tft.print(road);
  
  // Speed
  tft.fillRect(0, 145, SCREEN_WIDTH, 50, BG_COLOR);
  tft.setTextColor(navSpeed > 60 ? ACCENT_RED : ACCENT_GREEN);
  tft.setTextSize(4);
  tft.setCursor(20, 150);
  tft.print(navSpeed);
  tft.setTextColor(TEXT_DIM);
  tft.setTextSize(1);
  tft.setCursor(85, 170);
  tft.print("km/h");
  
  // ETA
  tft.setTextColor(ACCENT_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(30, 205);
  tft.print(navETA);
}

void loop() {
  server.handleClient();
  
  // Refresh connection screen periodically
  if (navRoad.isEmpty() && navSpeed == 0) {
    static uint32_t lastRefresh = 0;
    if (millis() - lastRefresh > 3000) {
      lastRefresh = millis();
      drawConnectionScreen();
    }
  }
  
  yield();
}
