# ECO-THROTTLE

## Monitor Throttle dan Proteksi Over Current

### 1. Deskripsi Proyek
ECO-THROTTLE merupakan proyek simulasi sistem
monitoring throttle dan proteksi arus berlebih
menggunakan ESP32 pada platform Wokwi.

### 2. Komponen
- ESP32 DevKit
- Potensiometer
- OLED SSD1306 128x64
- Buzzer

### 3. Cara Kerja
- Potensiometer berfungsi sebagai throttle.
- ESP32 membaca nilai analog dari potensiometer.
- Arus baterai disimulasikan berdasarkan
  persentase throttle.
- OLED menampilkan throttle, arus, dan status.
- Buzzer aktif ketika arus melebihi 25 A.
- Alarm mati ketika arus turun di bawah 22 A.

### 4. Software yang Digunakan
- Wokwi
- Visual Studio Code
- GitHub

### 5. Struktur File
- sketch.ino
- diagram.json
- libraries.txt
- README.md

### 6. Dokumentasi Rangkaian
Akan ditambahkan.

### 7. Dokumentasi OLED
Akan ditambahkan.

### 8. Kendala
Akan dijelaskan setelah pengujian.

### 9. Link Wokwi
Masukkan link proyek Wokwi di sini.