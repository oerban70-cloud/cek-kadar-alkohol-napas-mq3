// ============================================================
//  Cek Kadar Alkohol Napas Sebelum Berkendara
//  Sensor MQ-3 + OLED SSD1306 128x64 + Buzzer Pasif + ESP32
// ------------------------------------------------------------
//  Tiup sensor MQ-3, alat membaca uap alkohol di napas dan
//  menampilkan hasilnya di layar OLED: "AMAN" bila nilai
//  analog di bawah ambang, "JANGAN MENYETIR" bila di atas
//  ambang — disertai bunyi buzzer sebagai peringatan.
//
//  PERINGATAN JUJUR: ini alat PERKIRAAN buatan sendiri (DIY),
//  BUKAN alat ukur resmi dan BUKAN pengganti breathalyzer
//  polisi. Nilai analog MQ-3 dipengaruhi suhu, kelembapan,
//  asap rokok, dan uap lain. Ambang di bawah ini HANYA contoh
//  awal — kalibrasi sendiri dengan udara bersih sebagai
//  acuan sebelum dipakai. Jangan pernah mengemudi bila
//  merasa mabuk, apa pun kata alat ini.
//
//  Library yang dibutuhkan (Arduino Library Manager):
//    - Adafruit SSD1306 by Adafruit
//    - Adafruit GFX Library by Adafruit
//    - Adafruit BusIO by Adafruit
//    (Wire bawaan ESP32 core, tidak perlu instal)
// ============================================================

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

// ---------------- KONFIGURASI ----------------

// Sensor MQ-3: output analog A0 -> GPIO34 (hanya input analog,
// ADC1, rentang baca 0-4095). Semakin tinggi kadar uap alkohol,
// semakin tinggi nilai analog yang dibaca.
const uint8_t PIN_MQ3_ANALOG = 34;

// Sensor MQ-3: output digital D0 -> GPIO35 (OPSIONAL, tidak
// wajib disambung). D0 berubah HIGH/LOW mengikuti potensiometer
// di modul; di sketch ini hanya dibaca dan dicetak ke Serial
// sebagai info tambahan, keputusan memakai nilai analog A0.
const uint8_t PIN_MQ3_DIGITAL = 35;

// OLED SSD1306 128x64: bus I2C, SDA -> GPIO21, SCL -> GPIO22
// (pin I2C bawaan ESP32). Alamat I2C modul yang umum 0x3C;
// bila layar gelap, coba 0x3D dengan pemindai I2C.
const uint8_t ALAMAT_OLED = 0x3C;
const uint8_t LEBAR_OLED = 128;
const uint8_t TINGGI_OLED = 64;
const uint8_t PIN_SDA_OLED = 21;
const uint8_t PIN_SCL_OLED = 22;

// Buzzer pasif: satu kaki -> GPIO25, kaki lain -> GND.
// Buzzer pasif butuh sinyal nada dari ESP32 (tone), bukan
// sekadar HIGH seperti buzzer aktif.
const uint8_t PIN_BUZZER = 25;

// Kecepatan Serial untuk log pembacaan.
const unsigned long KECEPATAN_SERIAL = 115200;

// Ambang contoh (nilai ADC 0-4095): di bawah ambang = "AMAN",
// sama dengan atau di atas ambang = "JANGAN MENYETIR".
// Nilai ini HANYA contoh awal dari datasheet MQ-3 (rentang
// deteksi 0,05-10 mg/L) — kalibrasi dengan udara bersih:
// catat nilai udara bersih, lalu set ambang di atasnya
// dengan jarak yang aman. Jangan pakai angka ini mentah-mentah
// untuk keputusan berkendara.
const uint16_t AMBANG_ALKOHOL_ANALOG = 1500;

// Waktu pemanasan sensor (milidetik): heater MQ-3 (5V, sekitar
// 150 mA) butuh sekitar 20 detik sebelum pembacaan stabil.
// Selama pemanasan, layar menampilkan hitung mundur dan
// pembacaan belum dipakai untuk keputusan.
const unsigned long WAKTU_PEMANASAN_MS = 20000;

// Jeda antar pembacaan (milidetik): baca tiap 500 ms supaya
// layar tidak berkedip dan angka sempat dibaca.
const unsigned long INTERVAL_BACA_MS = 500;

// Nada peringatan buzzer: 2000 Hz selama 300 ms setiap
// pembacaan berbahaya.
const uint16_t FREKUENSI_BUZZER_HZ = 2000;
const uint16_t DURASI_BUNYI_MS = 300;

// ---------------- OBJEK ----------------

Adafruit_SSD1306 oled(LEBAR_OLED, TINGGI_OLED, &Wire, -1);

// ---------------- VARIABEL ----------------

bool sensorSiap = false;
unsigned long waktuMulai = 0;
unsigned long waktuBacaTerakhir = 0;
uint16_t nilaiAlkoholTerakhir = 0;
bool statusBerbahayaTerakhir = false;

// ---------------- FUNGSI ----------------

// Menampilkan layar hitung mundur selama pemanasan sensor.
void tampilkanPemanasan(unsigned long sisaMs) {
  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.println("PEMANASAN");
  oled.setTextSize(3);
  oled.setCursor(30, 28);
  oled.print(sisaMs / 1000);
  oled.print(" dtk");
  oled.setTextSize(1);
  oled.setCursor(0, 56);
  oled.println("Tunggu sensor stabil");
  oled.display();
}

// Membaca nilai analog MQ-3 (0-4095). Dipanggil hanya setelah
// pemanasan selesai.
uint16_t bacaKadarAlkohol() {
  return analogRead(PIN_MQ3_ANALOG);
}

// Menentukan status dari nilai analog: true bila berbahaya
// (sama dengan atau di atas ambang), false bila aman.
bool tentukanBerbahaya(uint16_t nilaiAnalog) {
  return nilaiAnalog >= AMBANG_ALKOHOL_ANALOG;
}

// Menampilkan hasil di OLED: nilai analog besar di tengah,
// status "AMAN" atau "JANGAN MENYETIR" di bawahnya.
void tampilkanHasil(uint16_t nilaiAnalog, bool berbahaya) {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.println("KADAR ALKOHOL NAPAS");
  oled.setTextSize(3);
  oled.setCursor(20, 16);
  oled.print(nilaiAnalog);
  oled.setTextSize(1);
  oled.setCursor(0, 44);
  if (berbahaya) {
    oled.setTextSize(2);
    oled.println("JANGAN");
    oled.println("MENYETIR!");
  } else {
    oled.setTextSize(2);
    oled.println("AMAN");
    oled.setTextSize(1);
    oled.print("Ambang: ");
    oled.print(AMBANG_ALKOHOL_ANALOG);
  }
  oled.display();
}

// Membunyikan buzzer sekali sebagai peringatan bahaya.
void bunyikanPeringatan() {
  tone(PIN_BUZZER, FREKUENSI_BUZZER_HZ, DURASI_BUNYI_MS);
}

// Mencetak satu baris log ke Serial: nilai analog, status,
// dan status digital D0 (bila disambung).
void cetakLog(uint16_t nilaiAnalog, bool berbahaya) {
  Serial.print("MQ-3 analog: ");
  Serial.print(nilaiAnalog);
  Serial.print(" | D0: ");
  Serial.print(digitalRead(PIN_MQ3_DIGITAL) == HIGH ? "HIGH" : "LOW");
  Serial.print(" | Status: ");
  Serial.println(berbahaya ? "JANGAN MENYETIR" : "AMAN");
}

// ---------------- SETUP & LOOP ----------------

void setup() {
  Serial.begin(KECEPATAN_SERIAL);
  pinMode(PIN_MQ3_DIGITAL, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  // Bus I2C untuk OLED (SDA GPIO21, SCL GPIO22).
  Wire.begin(PIN_SDA_OLED, PIN_SCL_OLED);

  // Nyalakan OLED; bila gagal, beri tahu lewat Serial dan
  // tetap jalan (log Serial masih menampilkan hasil).
  if (!oled.begin(SSD1306_SWITCHCAPVCC, ALAMAT_OLED)) {
    Serial.println("OLED tidak ditemukan di 0x3C! Cek kabel SDA/SCL.");
  } else {
    oled.clearDisplay();
    oled.display();
  }

  waktuMulai = millis();
  Serial.println("Cek kadar alkohol napas — MQ-3 + OLED + ESP32");
  Serial.println("Pemanasan sensor 20 detik, mohon tunggu...");
}

void loop() {
  unsigned long sekarang = millis();

  // Tahap 1: pemanasan 20 detik — tampilkan hitung mundur,
  // belum ada keputusan.
  if (!sensorSiap) {
    unsigned long berlalu = sekarang - waktuMulai;
    if (berlalu >= WAKTU_PEMANASAN_MS) {
      sensorSiap = true;
      Serial.println("Sensor siap. Tiup perlahan ke arah sensor MQ-3.");
    } else {
      tampilkanPemanasan(WAKTU_PEMANASAN_MS - berlalu);
      delay(200);
      return;
    }
  }

  // Tahap 2: baca tiap INTERVAL_BACA_MS, tampilkan hasil,
  // bunyikan buzzer bila berbahaya.
  if (sekarang - waktuBacaTerakhir >= INTERVAL_BACA_MS) {
    waktuBacaTerakhir = sekarang;
    nilaiAlkoholTerakhir = bacaKadarAlkohol();
    statusBerbahayaTerakhir = tentukanBerbahaya(nilaiAlkoholTerakhir);
    tampilkanHasil(nilaiAlkoholTerakhir, statusBerbahayaTerakhir);
    cetakLog(nilaiAlkoholTerakhir, statusBerbahayaTerakhir);
    if (statusBerbahayaTerakhir) {
      bunyikanPeringatan();
    }
  }
}
