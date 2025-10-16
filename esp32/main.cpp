
#define BLYNK_TEMPLATE_ID "<REPLACE_ME>"  // ID template Blynk untuk menghubungkan proyek ke server Blynk
#define BLYNK_TEMPLATE_NAME "Template PSK 3"  // Nama template Blynk yang digunakan
#define BLYNK_AUTH_TOKEN "<REPLACE_ME>"  // Token otentikasi Blynk untuk proyek ini
#define BLYNK_PRINT Serial

#include "HX711.h"              // Memasukkan pustaka HX711 untuk load cell
#include <Wire.h>               // Memasukkan pustaka Wire untuk I2C
#include <LiquidCrystal_I2C.h>  // Memasukkan pustaka LCD I2C
#include <elapsedMillis.h>      // Memasukkan pustaka elapsedMillis untuk penghitungan waktu
#include "DHT.h"                // Memasukkan pustaka DHT untuk sensor suhu dan kelembaban
#include <WiFi.h>
#include <WiFiManager>
#include <BlynkSimpleEsp32.h>


// Mendefinisikan pin untuk load cell 1
#define DOUT_MAKAN 2 // Pin DOUT Load Cell 1
#define SCK_MAKAN 3  // Pin SCK Load Cell 1
// Mendefinisikan pin untuk load cell 2
#define DOUT_MINUM 4 // Pin DOUT Load Cell 2
#define SCK_MINUM 5  // Pin SCK Load Cell 2

#define DHTPIN 8     // Pin untuk sensor DHT22
#define DHTTYPE DHT22 // Tipe sensor DHT22

#define RX_PIN 3
#define TX_PIN 1

const int ldrPin = 35;  // Pin LDR terhubung ke GPIO35 (ADC)
const int relayPin = 13; // Pin Relay terhubung ke GPIO13
const int lightThreshold = 1000; // Sesuaikan nilai ini berdasarkan kondisi pencahayaan

HX711 scale1; // Membuat objek HX711 untuk load cell pertama
HX711 scale2; // Membuat objek HX711 untuk load cell kedua
DHT dht(DHTPIN, DHTTYPE); // Membuat objek DHT untuk sensor DHT22
WiFiManager wm; // Membuat objek WiFiManager untuk mengurusi koneksi wifi

// Membuat objek LCD dengan alamat I2C 0x27 dan ukuran 20x4
LiquidCrystal_I2C lcd(0x27, 20, 4);

// Inisialisasi nilai kalibrasi awal untuk kedua load cell
float calibration_makan = 372; // Nilai kalibrasi load cell 1
float calibration_minum = 426; // Nilai kalibrasi load cell 2

// Variabel untuk menyimpan pembacaan load cell dan DHT
float makan, minum;
int makan_g, minum_g;
int suhu, kelembaban;

// Variabel elapsedMillis untuk menghitung waktu berlalu
elapsedMillis timeElapsed;

// Interval waktu pembaruan tampilan dalam milidetik (1 detik = 1000 ms)
unsigned long displayInterval = 1000;

void setup() {
	Serial.begin(9600); // Memulai komunikasi serial dengan baud rate 9600
	Serial1.begin(115200, SERIAL_8N1, RX_PIN, TX_PIN); 
	lcd.begin();        // Menginisialisasi LCD
	lcd.backlight();    // Menyalakan backlight LCD
	lcd.setCursor(3, 0);
	lcd.print("Selamat Datang!");
	lcd.setCursor(4, 1);
	lcd.print("PET House IoT");
	lcd.setCursor(1, 3);
	lcd.print("-- KELOMPOK PSK --");
	delay(1000);        // Menunggu selama 1 detik
	wmConnectWiFi(); // Menghubungkan ke wifi
	lcd.clear();
	delay(1000);
	dht.begin();        // Memulai sensor DHT22


	// Menginisialisasi dan men-tare load cell pertama
	scale1.begin(DOUT_MAKAN, SCK_MAKAN);
	scale1.set_scale();
	scale1.tare();

	// Menginisialisasi dan men-tare load cell kedua
	scale2.begin(DOUT_MINUM, SCK_MINUM);
	scale2.set_scale();
	scale2.tare();

	Serial.println("HX711 Kalibrasi");
	Serial.println("Pastikan tidak ada benda di atas load cell.");
	Serial.println("Letakan benda yang diketahui beratnya.");
	Serial.println("Tekan + atau a untuk meningkatkan faktor kalibrasi 1.");
	Serial.println("Tekan - atau z untuk mengurangi faktor kalibrasi 1.");
	Serial.println("Tekan m untuk meningkatkan faktor kalibrasi 2.");
	Serial.println("Tekan n untuk mengurangi faktor kalibrasi 2.");

	// Inisialisasi pin relay sebagai output
	pinMode(relayPin, OUTPUT);

	// Inisialisasi pin LDR sebagai input
	pinMode(ldrPin, INPUT);

	// Mulai dengan relay dalam keadaan mati
	digitalWrite(relayPin, LOW);
}

void loop() {
	// Cek apakah waktu yang ditentukan sudah berlalu
	if (timeElapsed >= displayInterval) {
		timeElapsed = 0; // Reset waktu

		bacaDHT22();       // Panggil fungsi untuk membaca sensor DHT22
		bacaLoadCell();    // Panggil fungsi untuk membaca load cell
		bacaLdr();         // Panggil fungsi untuk membaca nilai LDR
		tampilkanData();   // Panggil fungsi untuk menampilkan data di LCD
	}



	// Penundaan pembacaan berikutnya
	delay(1000); // Pembacaan setiap 1 detik

	// Cek input dari Serial untuk kalibrasi
	if (Serial.available()) {
		char temp = Serial.read(); // Membaca karakter input
		// Menambah atau mengurangi faktor kalibrasi sesuai input
		if (temp == '+' || temp == 'a') calibration_makan += 1;
		else if (temp == '-' || temp == 'z') calibration_makan -= 1;
		else if (temp == 'm') calibration_minum += 1;
		else if (temp == 'n') calibration_minum -= 1;
	}
	
	if (Serial1.available()) {
	    char ipv4 = Serial1.read();
	    Serial1.println(ipv4);
	}
}

// Fungsi untuk membaca data dari sensor DHT22
void bacaDHT22() {
	suhu = dht.readTemperature();
	kelembaban = dht.readHumidity();
	Serial.print("Suhu: ");
	Serial.print(suhu);
	Serial.print(" C, Kelembaban: ");
	Serial.print(kelembaban);
	Serial.println(" %");
}

// Fungsi untuk membaca data dari load cell
void bacaLoadCell() {
	scale1.set_scale(calibration_makan);
	scale2.set_scale(calibration_minum);

	makan = scale1.get_units(3);
	makan_g = scale1.get_units(3);
	if (makan < 0) makan = 0.00;
	if (makan_g < 0) makan_g = 0;

	minum = scale2.get_units(3);
	minum_g = scale2.get_units(3);
	if (minum < 0) minum = 0.00;
	if (minum_g < 0) minum_g = 0;

	Serial.print("Pembacaan Load Cell 1: ");
	Serial.print(makan);
	Serial.print(" grams, calibration_makan: ");
	Serial.println(calibration_makan);

	Serial.print("Pembacaan Load Cell 2: ");
	Serial.print(minum);
	Serial.print(" grams, calibration_minum: ");
	Serial.println(calibration_minum);
}

// Fungsi untuk menampilkan data di LCD
void tampilkanData() {
	lcd.setCursor(0, 1);
	lcd.print("S.KLM: ");
	lcd.print(suhu, 1); // Menampilkan suhu dengan 1 angka di belakang koma
	lcd.print((char)223);
	lcd.print("C");
	lcd.print(" | ");
	lcd.setCursor(14, 1);
	lcd.print(kelembaban, 1); // Menampilkan kelembaban dengan 1 angka di belakang koma
	lcd.print("%");

	lcd.setCursor(0, 2);
	lcd.print("MAKAN: ");
	lcd.setCursor(7, 2);
	lcd.print(makan / 1000); // Menampilkan berat dalam kilogram
	lcd.print(" | ");
	lcd.setCursor(14, 2);
	if (makan_g < 10) lcd.print("000");
	else if (makan_g < 100) lcd.print("00");
	else if (makan_g < 1000) lcd.print("0");
	lcd.print(makan_g);
	lcd.print(" g");

	lcd.setCursor(0, 3);
	lcd.print("MINUM: ");
	lcd.setCursor(7, 3);
	lcd.print(minum / 1000); // Menampilkan berat dalam kilogram
	lcd.print(" | ");
	lcd.setCursor(14, 3);
	if (minum_g < 10) lcd.print("000");
	else if (minum_g < 100) lcd.print("00");
	else if (minum_g < 1000) lcd.print("0");
	lcd.print(minum_g);
	lcd.print(" g");
}


void wmConnectWiFi(char* fallbackSSID, char* fallbackPassword = "4kb05") {
	// Fungsi untuk menghubungkan ke WiFi menggunakan pustaka WiFi Manager
	Serial.println("[INFO] Connecting to WiFi. Please wait...");  // Menampilkan pesan informasi saat mencoba menghubungkan ke WiFi

	bool isConnected = wm.autoConnect(fallbackSSID, fallbackPassword);
	// Menggunakan fungsi autoConnect dari WiFi Manager untuk mencoba koneksi dengan SSID dan password cadangan
	// Fungsi ini mengembalikan true jika koneksi berhasil, false jika gagal.
	// jika gagal, mode wifi akan berubah menjadi access point

	if (!isConnected) {
		Serial.println("[**FAILED**] Could not connect to a wifi network :(");
		// Menampilkan pesan gagal jika tidak bisa terhubung ke jaringan WiFi

		Serial.println("[INFO] Starting an access point instead.");
		// Menampilkan pesan bahwa perangkat akan membuat Access Point sebagai pengganti koneksi WiFi

		Serial.print("[INFO] Access Point name: ");
		Serial.println(fallbackSSID);  // Menampilkan nama SSID Access Point yang dibuat
	} else {
		Serial.println("[SUCCESS] Connected to a wifi network. Yeayyyy ^_~");
		// Menampilkan pesan sukses jika berhasil terhubung ke jaringan WiFi
	}
}

void bacaLdr() {
	// Membaca nilai analog dari LDR
	int ldrValue = analogRead(ldrPin);

	// Mencetak nilai LDR ke Serial Monitor
	Serial.print("Nilai LDR: ");
	Serial.println(ldrValue);

	// Memeriksa apakah lingkungan cukup gelap (nilai LDR tinggi)
	if (ldrValue < lightThreshold) {
		// Jika gelap, nyalakan relay (aktifkan LED Bulb)
		digitalWrite(relayPin, HIGH);
		Serial.println("Lingkungan Gelap, Relay Aktif (LED Menyala)");
	} else {
		// Jika terang, matikan relay (matikan LED Bulb)
		digitalWrite(relayPin, LOW);
		Serial.println("Lingkungan Terang, Relay Mati (LED Mati)");
	}
}
