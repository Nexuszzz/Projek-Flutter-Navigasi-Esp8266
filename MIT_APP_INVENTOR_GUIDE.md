# MIT App Inventor - CatDrive Navigation App

## 📱 Cara Import Project

### Step 1: Buka MIT App Inventor
1. Buka browser: **https://ai2.appinventor.mit.edu**
2. Login dengan akun Google

### Step 2: Buat Project Baru
1. Klik **"Start new project"**
2. Nama: **CatDriveNav**

### Step 3: Copy-Paste Blocks (Lihat panduan di bawah)

---

## 🎨 DESIGNER (Tampilan)

### Komponen yang dibutuhkan:

**Screen1:**
- Dari Palette → User Interface:
  - `Label` (nama: lblStatus) - untuk status
  - `Label` (nama: lblLastNotif) - notifikasi terakhir
  - `TextBox` (nama: txtIP) - input IP ESP8266
  - `Button` (nama: btnConnect) - tombol test
  
- Dari Palette → Connectivity:
  - `Web` (nama: Web1) - untuk HTTP request

- Dari Palette → Sensors:
  - `NotifListener` - Extension (lihat cara install di bawah)

### Layout:
```
┌─────────────────────────┐
│   CatDrive Navigator    │
├─────────────────────────┤
│ Status: [lblStatus]     │
├─────────────────────────┤
│ ESP IP: [txtIP_____]    │
│ [btnConnect]            │
├─────────────────────────┤
│ Last Notification:      │
│ [lblLastNotif]          │
└─────────────────────────┘
```

---

## 🧩 BLOCKS (Logic)

### Block 1: When Button Click - Test Connection
```
when btnConnect.Click
  set Web1.Url to join("http://", txtIP.Text, ":9600")
  call Web1.PostText with text '{"navigation":{"next_road":"Test","next_road_distance":"100m"}}'
```

### Block 2: When Notification Received
```
when NotifListener.NotificationReceived
  packageName, title, text, subText
  
  if packageName = "com.google.android.apps.maps"
    set lblLastNotif.Text to join(title, " - ", text)
    set Web1.Url to join("http://", txtIP.Text, ":9600")
    call Web1.PostText with text 
      join('{"navigation":{"next_road":"', title, '","next_road_distance":"', text, '"}}')
```

### Block 3: Web Response
```
when Web1.GotText
  responseContent, responseCode
  
  if responseCode = 200
    set lblStatus.Text to "✓ Sent!"
  else
    set lblStatus.Text to "✗ Error"
```

---

## 📦 Install Extension NotifListener

MIT App Inventor tidak punya NotificationListener bawaan. Anda perlu:

### Opsi A: Pakai Extension (Lebih Mudah)
1. Download extension dari: https://community.appinventor.mit.edu/t/notification-listener-extension/
2. Di App Inventor: Palette → Extension → Import Extension → pilih file .aix

### Opsi B: Manual Input (Tanpa Extension)
Jika tidak mau pakai extension, Anda bisa:
1. Tambah TextBox untuk input manual
2. User ketik nama jalan + jarak sendiri
3. Klik button untuk kirim

---

## 🔧 Konfigurasi

1. **IP Address**: Isi dengan `192.168.4.1` jika ESP mode AP
2. **Port**: Sudah hardcode 9600

---

## 📲 Install ke HP

1. Di App Inventor, klik **Build** → **App (provide QR code)**
2. Scan QR dengan HP
3. Install APK
4. Beri izin "Notification Access" di settings HP

---

## ⚠️ Catatan Penting

- HP harus connect ke WiFi "CatDrive-Nav" (dari ESP8266)
- Aktifkan Notification Access untuk app ini
- Buka Google Maps dan mulai navigasi
- Data akan otomatis terkirim ke ESP8266!
