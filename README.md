# Cek Kadar Alkohol Napas Sebelum Berkendara — Sensor MQ-3 + OLED SSD1306 + ESP32

Habis minum semalam, yakin aman menyetir pagi ini? Alat kecil ini
membaca uap alkohol di napasmu dengan sensor MQ-3, lalu menampilkan
hasilnya di layar OLED: "AMAN" bila nilai analog di bawah ambang,
"JANGAN MENYETIR" bila di atas ambang — disertai bunyi buzzer sebagai
peringatan.

Video penjelasan (60 detik):
https://youtube.com/shorts/LpbbrZWNl14

## Kejujuran soal batasan

Ini adalah alat PERKIRAAN buatan sendiri (DIY), BUKAN alat ukur resmi
dan BUKAN pengganti breathalyzer polisi. Nilai analog MQ-3 dipengaruhi
suhu, kelembapan, asap rokok, dan uap lain selain alkohol. Ambang di
sketch ini HANYA contoh awal — kalibrasi sendiri dengan udara bersih
sebagai acuan sebelum dipakai. Jangan pernah mengemudi bila merasa
mabuk, apa pun kata alat ini.

Sensor MQ-3 butuh pemanasan sekitar 20 detik sebelum pembacaan
stabil: heater di dalamnya (5V, sekitar 150 mA) harus panas dulu.
Selama pemanasan, layar menampilkan hitung mundur dan alat belum
mengambil keputusan apa pun.

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| Sensor MQ-3 (modul) | Mendeteksi uap alkohol, output analog A0 + digital D0 |
| OLED SSD1306 128x64 I2C (0x3C) | Menampilkan nilai analog + status AMAN / JANGAN MENYETIR |
| Buzzer pasif | Bunyi peringatan saat hasil di atas ambang |
| Adaptor USB 5V 2A | Catu daya |

## Wiring

| Dari | Ke |
|---|---|
| MQ-3 A0 | GPIO34 |
| MQ-3 D0 | GPIO35 (opsional, hanya dibaca untuk log Serial) |
| MQ-3 VCC | 5V (dari adaptor) |
| MQ-3 GND | GND |
| OLED SDA | GPIO21 |
| OLED SCL | GPIO22 |
| OLED VCC | 5V (dari adaptor) |
| OLED GND | GND |
| Buzzer + | GPIO25 |
| Buzzer - | GND |
| Adaptor 5V | VIN ESP32 |
| Adaptor GND | GND |

OLED SSD1306 memakai bus I2C bawaan ESP32 (SDA GPIO21, SCL GPIO22).
Alamat I2C modul yang umum adalah 0x3C; bila layar gelap, coba 0x3D.

## Cara kerja

1. Saat dinyalakan, alat memanaskan sensor MQ-3 selama 20 detik
   (`WAKTU_PEMANASAN_MS`). Layar menampilkan hitung mundur.
2. Setelah pemanasan selesai, alat membaca nilai analog A0 setiap
   500 ms (`INTERVAL_BACA_MS`). Nilai ADC ESP32 berkisar 0-4095;
   semakin tinggi kadar uap alkohol, semakin tinggi nilainya.
3. Nilai dibandingkan dengan ambang contoh `AMBANG_ALKOHOL_ANALOG`
   (1500). Di bawah ambang, layar menampilkan "AMAN". Sama dengan
   atau di atas ambang, layar menampilkan "JANGAN MENYETIR!" dan
   buzzer berbunyi (2000 Hz, 300 ms) pada tiap pembacaan berbahaya.
4. Setiap pembacaan juga dicetak ke Serial, contohnya:

```
MQ-3 analog: 812 | D0: LOW | Status: AMAN
MQ-3 analog: 2140 | D0: HIGH | Status: JANGAN MENYETIR
```

Menurut lembar data MQ-3, rentang deteksinya 0,05-10 mg/L alkohol.
Karena itu angka analognya hanya perkiraan kasar kadar alkohol,
bukan pengukuran presisi — dan ambang 1500 di atas harus
dikalibrasi ulang dengan udara bersih di tempatmu sebelum
alat dipakai untuk keputusan apa pun.

## Konfigurasi

Semua pengaturan ada di bagian atas sketch
`CekKadarAlkoholNapasMq3/CekKadarAlkoholNapasMq3.ino`:

| Konstanta | Nilai | Keterangan |
|---|---|---|
| `PIN_MQ3_ANALOG` | GPIO34 | Output analog A0 sensor MQ-3 |
| `PIN_MQ3_DIGITAL` | GPIO35 | Output digital D0 sensor MQ-3 (opsional) |
| `ALAMAT_OLED` | 0x3C | Alamat I2C OLED SSD1306 |
| `PIN_SDA_OLED` / `PIN_SCL_OLED` | GPIO21 / GPIO22 | Bus I2C OLED |
| `PIN_BUZZER` | GPIO25 | Buzzer pasif |
| `AMBANG_ALKOHOL_ANALOG` | 1500 | Ambang contoh (nilai ADC 0-4095) — kalibrasi sendiri |
| `WAKTU_PEMANASAN_MS` | 20000 | Pemanasan sensor 20 detik |
| `INTERVAL_BACA_MS` | 500 | Jeda antar pembacaan |
| `FREKUENSI_BUZZER_HZ` / `DURASI_BUNYI_MS` | 2000 Hz / 300 ms | Nada peringatan buzzer |

## Hasil compile (terverifikasi)

- Board: ESP32 Dev Module (ESP32 core 4.0.0)
- Arduino CLI 1.6.0, compile 1 Des 2026
- Sketch: 343.227 byte (26% dari 1.310.720 byte)
- RAM (global): 25.092 byte (7% dari 327.680 byte)
- Library: Adafruit SSD1306 2.5.18, Adafruit GFX Library 2.0.0,
  Adafruit BusIO 1.17.4 (tersedia di folder `libraries/`)

## Skema

![Skema](schematic.png)

## Lisensi

MIT — lihat file `LICENSE`.
