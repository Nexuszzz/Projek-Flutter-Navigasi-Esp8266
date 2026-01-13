# CatDrive Navigator - Setup Cepat (5 Menit)

## 🎯 Cara Tercepat: Web Interface di HP

Karena MIT App Inventor perlu extension yang ribet, saya siapin **alternatif paling simple**:

ESP8266 sudah punya **web interface bawaan**! Tinggal buka browser di HP.

---

## 🚀 Cara Pakai (Super Simple)

### Step 1: Upload Sketch
Upload `esp8266_catdrive_ap.ino` ke ESP8266

### Step 2: Connect HP ke WiFi ESP
- Buka Settings → WiFi di HP
- Connect ke: **CatDrive-Nav**
- Password: **catdrive123**

### Step 3: Buka Browser di HP
- Buka Chrome/Browser
- Ketik: **http://192.168.4.1**
- Akan muncul form untuk input navigasi!

### Step 4: Manual Input atau Demo
- Klik "Demo" untuk test
- Atau isi form manual

---

## 📱 Untuk Navigasi Otomatis Nanti

Jika ingin otomatis dari Google Maps, ada 2 pilihan:

### Pilihan 1: Tasker (Bayar Rp 45rb)
- Paling powerful
- Bisa baca semua notifikasi

### Pilihan 2: AutoNotification + IFTTT (Gratis)
- Butuh setup lebih banyak
- Tapi free

### Pilihan 3: Custom Android App
- Build dari source CatDrive
- Butuh Android Studio

---

## 💡 Rekomendasi Sekarang

**Test dulu pakai web interface!** 

Kalau ESP + display sudah jalan dengan baik, baru pikirin otomasi dari Google Maps.

Buka: http://192.168.4.1 setelah HP connect ke WiFi CatDrive-Nav
