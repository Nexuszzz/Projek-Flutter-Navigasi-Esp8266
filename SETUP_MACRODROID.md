# Setup Navigasi Real dengan MacroDroid (GRATIS)

## 📱 Langkah-langkah Setup

### 1. Install Aplikasi di Android

Download dari Play Store:
- **MacroDroid** (gratis) - https://play.google.com/store/apps/details?id=com.arlosoft.macrodroid
- **Google Maps** (sudah ada)

### 2. Beri Izin MacroDroid

1. Buka MacroDroid
2. Ikuti setup wizard
3. **PENTING**: Aktifkan "Notification Access"
   - Settings → Apps → Special access → Notification access
   - Centang MacroDroid

### 3. Buat Macro Baru

**Trigger (Pemicu):**
- Pilih: `Device Events` → `Notification`
- App: `Google Maps` (com.google.android.apps.maps)
- Notification Type: `Notification Received`

**Action (Aksi):**
- Pilih: `Connectivity` → `HTTP Request`
- Method: `POST`
- URL: `http://[IP_ESP8266]:9600`
- Body: (lihat template di bawah)

### 4. Template HTTP Body

```
{"navigation":{"next_road":"[notification_title]","next_road_distance":"[notification_text]"}}
```

**Variabel MacroDroid:**
- `[notification_title]` = Judul notifikasi (nama jalan)
- `[notification_text]` = Text notifikasi (jarak)

---

## 🔧 Konfigurasi Detail MacroDroid

### Macro 1: Navigation Update

```
TRIGGER:
  - Notification Received
  - Application: Google Maps
  - Contains text: (kosong - semua notifikasi)

CONSTRAINTS:
  - (none)

ACTIONS:
  1. HTTP Request (POST)
     URL: http://192.168.1.XXX:9600
     Content-Type: text/plain
     Body: {"navigation":{"next_road":"[not_title]","next_road_distance":"[not_text]"}}
```

### Macro 2: Speed Update (Opsional)

Untuk kecepatan, butuh app GPS tambahan atau baca dari notifikasi Waze.

---

## 📝 Catatan Penting

1. **Ganti IP Address** dengan IP ESP8266 Anda
2. **HP dan ESP8266 harus di WiFi yang sama**
3. Atau buat ESP8266 sebagai **Hotspot** (Access Point mode)
4. Format notifikasi Google Maps bisa berbeda tiap versi - mungkin perlu adjustment

---

## 🧪 Test

1. Upload `esp8266_catdrive_nav.ino` ke ESP8266
2. Catat IP dari Serial Monitor
3. Buka Google Maps di HP → mulai navigasi
4. Cek layar ESP8266 - harusnya muncul data navigasi!

---

## ⚠️ Troubleshooting

| Masalah | Solusi |
|---------|--------|
| Tidak konek | Pastikan IP benar, WiFi sama |
| Data tidak muncul | Cek format JSON, cek MacroDroid log |
| Notifikasi tidak terbaca | Pastikan Notification Access aktif |
