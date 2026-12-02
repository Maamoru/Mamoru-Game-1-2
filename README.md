<p align="center">
  <img src="https://raw.githubusercontent.com/Maamoru/Mamoru-FE/main/src/assets/brand/logo-full.png" alt="Mamoru Logo" width="200" />
</p>

<h1 align="center">Mamoru-Game-1-2 — ESP32 4-Button IoT Firmware</h1>

<p align="center">
  Firmware <strong>ESP32</strong> (PlatformIO / Arduino C++) untuk kontroler fisik 4 tombol warna <strong>Mamoru</strong> yang mengendalikan permainan <strong>Kedai Teaji</strong> (Mode <code>PRESS</code>) dan <strong>Pesta Makan</strong> (Mode <code>SELECT</code>) secara real-time melalui protokol <strong>MQTT</strong>.
</p>

<p align="center">
  <a href="https://maamoru.my.id">Live Website</a> ·
  <a href="https://github.com/Maamoru">Organisasi Maamoru</a> ·
  <a href="https://github.com/Maamoru/Mamoru-FE">Frontend</a> ·
  <a href="https://github.com/Maamoru/Mamoru-BE">Backend</a> ·
  <a href="https://github.com/Maamoru/Mamoru-Game-3">IoT Game 3</a>
</p>

---

## Fitur Firmware

- **4 Tombol Arcade Warna dengan Debouncing (35 ms):** Mendeteksi transisi `PRESS` (ditekan) dan `RELEASE` (dilepas) secara akurat untuk mendukung mekanik *press-and-hold* di **Kedai Teaji** maupun pilihan cepat di **Pesta Makan**.
- **Heartbeat Otomatis & MQTT LWT:** Mengirim status online (`rssi`, `uptimeMs`) setiap 15 detik ke `mamoru/device/{deviceId}/status` dan memanfaatkan **Last Will and Testament (LWT)** (`"online": false`) sehingga backend & frontend langsung mengetahui bila perangkat dimatikan atau terputus.
- **Auto-Reconnect WiFi & MQTT:** Otomatis menyambung ulang tanpa perlu restart manual jika jaringan WiFi atau broker MQTT terputus.
- **Umpan Balik LED Status:** Berkedip cepat saat menghubungkan WiFi, menyala stabil saat siap, dan berkedip selebrasi saat menerima pesan `mamoru/session/+/completed` dari backend setelah anak menyelesaikan sesi.

---

## Daftar Komponen (Bill of Materials)

| Komponen | Jumlah | Keterangan |
| --- | --- | --- |
| ESP32 DevKit V1 (30/38 pin) | 1 | Mikrokontroler utama dengan WiFi bawaan |
| Push Button Arcade Besar (Merah, Biru, Kuning, Hijau) | 4 | Tombol ergonomis aman untuk anak usia 3–6 tahun |
| Kabel Jumper & Enclosure Aman Anak | 1 set | Koneksi ke GPIO dengan internal pull-up |
| Adaptor / Power Bank 5V USB | 1 | Catu daya ESP32 |

---

## Diagram Pin & Wiring (GPIO Mapping)

Semua tombol menggunakan `INPUT_PULLUP` internal ESP32 — cukup hubungkan satu kaki tombol ke **GPIO** dan kaki lainnya ke **GND** (aktif `LOW` saat ditekan).

| Tombol | Warna / Fungsi di Game | GPIO ESP32 | Kaki Kedua |
| --- | --- | --- | --- |
| Merah (`RED`) | Stroberi (Kedai Teaji) · Daging (Pesta Makan) | `GPIO 18` | `GND` |
| Biru (`BLUE`) | Biru Telang (Kedai Teaji) · Air (Pesta Makan) | `GPIO 19` | `GND` |
| Kuning (`YELLOW`) | Mangga (Kedai Teaji) · Pisang (Pesta Makan) | `GPIO 21` | `GND` |
| Hijau (`GREEN`) | Matcha (Kedai Teaji) · Daun (Pesta Makan) | `GPIO 22` | `GND` |
| LED Status | Indikator koneksi WiFi/MQTT & selebrasi sesi | `GPIO 2` (Built-in LED) | — |

---

## Kontrak Topik MQTT

- **Publish Tombol:** `mamoru/device/{MAMORU_DEVICE_ID}/button`
  ```json
  { "button": "YELLOW", "action": "PRESS" }
  ```
  ```json
  { "button": "YELLOW", "action": "RELEASE" }
  ```
- **Publish Heartbeat / LWT:** `mamoru/device/{MAMORU_DEVICE_ID}/status` *(retained)*
  ```json
  { "deviceId": "mamoru-btn-01", "online": true, "rssi": -54, "uptimeMs": 45000 }
  ```
- **Subscribe Selebrasi Sesi:** `mamoru/session/+/completed`

---

## Cara Build & Flash ke ESP32

### Prasyarat
- [PlatformIO IDE](https://platformio.org/) (ekstensi VS Code) atau PlatformIO CLI (`pio`)
- Kabel data Micro-USB / USB-C sesuai board ESP32

### Langkah Instalasi

```bash
# 1. Clone repository
git clone https://github.com/Maamoru/Mamoru-Game-1-2.git
cd Mamoru-Game-1-2

# 2. Buat file konfigurasi lokal (di-ignore oleh git)
cp src/config.example.h src/config.h
```

Edit `src/config.h` sesuai WiFi dan MQTT broker yang terhubung ke `Mamoru-BE`:
```cpp
#define WIFI_SSID "NAMA_WIFI_KAMU"
#define WIFI_PASSWORD "PASSWORD_WIFI_KAMU"

#define MQTT_HOST "alamat-broker-mqtt-kamu"
#define MQTT_PORT 1883
#define MQTT_USERNAME ""
#define MQTT_PASSWORD ""

#define MAMORU_DEVICE_ID "mamoru-btn-01"
```

```bash
# 3. Compile firmware
pio run

# 4. Upload ke board ESP32
pio run --target upload

# 5. Pantau log serial (115200 baud)
pio device monitor
```

### Menguji Bersama Aplikasi Web
1. Pastikan `Mamoru-BE` terhubung ke MQTT broker yang sama (`GET /health` → `mqtt: connected`).
2. Atur `VITE_APP_MODE=production` pada `Mamoru-FE`.
3. Buka **Kedai Teaji** atau **Pesta Makan** — layar koneksi akan otomatis mendeteksi perangkat ESP32 (`READY`) dan merespons setiap tekanan tombol fisik secara real-time!
