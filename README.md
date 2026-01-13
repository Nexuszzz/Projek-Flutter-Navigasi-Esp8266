# ESP8266 Navigation Display with Flutter App

Proyek navigasi turn-by-turn yang menampilkan arah navigasi Google Maps pada layar TFT ESP8266.

## 📱 Komponen

### 1. Flutter App (Android)
Aplikasi Android untuk membaca notifikasi Google Maps dan mengirimkan data navigasi ke ESP8266.

**Lokasi:** `catdrive_flutter/`

**Fitur:**
- Membaca notifikasi Google Maps secara real-time
- Mengirim data ke ESP8266 via HTTP
- UI modern dengan dark theme
- Demo mode untuk testing

### 2. ESP8266 Arduino Code
Kode untuk ESP8266 dengan display ST7789 TFT.

**File:** `esp8266_catdrive_hotspot.ino`

**Fitur:**
- Connect ke hotspot HP
- Web server untuk menerima data navigasi
- Tampilan navigasi dengan direction arrows
- ETA dan speed display

## 🔧 Hardware Requirements

- ESP8266 (dengan board ABrobot atau sejenisnya)
- ST7789 TFT Display (135x240)
- Android phone dengan Google Maps

## 📋 Cara Penggunaan

1. **Upload kode ke ESP8266:**
   - Buka `esp8266_catdrive_hotspot.ino`
   - Ganti `HOTSPOT_NAME` dan `HOTSPOT_PASS` dengan nama/password hotspot HP
   - Upload ke ESP8266

2. **Install Flutter App:**
   - Build APK: `flutter build apk --debug`
   - Install `app-debug.apk` ke HP

3. **Penggunaan:**
   - Aktifkan hotspot HP
   - ESP8266 akan connect dan menampilkan IP
   - Buka app CatDrive → masukkan IP → Start
   - Buka Google Maps → mulai navigasi
   - Layar ESP akan menampilkan navigasi!

## 📂 Struktur Folder

```
├── catdrive_flutter/          # Flutter app source
│   ├── lib/
│   │   ├── main.dart          # Main app code
│   │   └── notification_service.dart  # Notification listener
│   └── pubspec.yaml
├── esp8266_catdrive_hotspot.ino  # ESP8266 main code
├── esp8266_catdrive_ap.ino       # Alternative AP mode
├── esp8266_catdrive_web.ino      # Web interface version
└── catdrive_simulator.py         # Python simulator for testing
```

## 📝 License

MIT License
