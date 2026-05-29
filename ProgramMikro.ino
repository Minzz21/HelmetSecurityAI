#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// ==========================================
// 1. KONFIGURASI WIFI & TELEGRAM
// ==========================================
const char* ssid = "Malware.exe";           
const char* password = "12345678";        
#define BOT_TOKEN "8604837076:AAEAVWS9rCt42gcw5RXOJf_GdEqrzm8u14Y"    
#define CHAT_ID "6150923912" 

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

// ==========================================
// 2. KONFIGURASI PIN ESP32
// ==========================================
const int vibPin = 5;       // Pin D0 (Digital Output) Sensor SW-420 ke GPIO 5
const int buzzerPin = 19;   // Pin Positif Buzzer ke GPIO 19

// ==========================================
// 3. VARIABEL SISTEM & LOGIKA
// ==========================================
bool isArmed = false;            
bool alarmTriggered = false;     

int botRequestDelay = 1000;      
unsigned long lastTimeBotRan;

// Variabel untuk Logika Observasi 3 Detik
bool isDetecting = false;          
unsigned long detectStartTime = 0; 
int vibrationCount = 0;            // Menghitung jumlah denyut getaran
int lastVibState = LOW;            // Menyimpan status getaran sebelumnya

// ==========================================
// FUNGSI MEMPROSES PESAN TELEGRAM
// ==========================================
void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = bot.messages[i].chat_id;
    String text = bot.messages[i].text;

    if (chat_id != CHAT_ID) continue; 

    if (text == "On") {
      isArmed = true;
      alarmTriggered = false;
      isDetecting = false;
      digitalWrite(buzzerPin, LOW); // Pastikan buzzer mati
      bot.sendMessage(chat_id, "🔒 Mode Siaga AKTIF!\nSistem memantau getaran.", "");
    }
    else if (text == "Off") {
      isArmed = false;
      alarmTriggered = false;
      isDetecting = false;
      digitalWrite(buzzerPin, LOW); // Matikan buzzer jika sedang bunyi
      bot.sendMessage(chat_id, "🔓 Mode Siaga DIMATIKAN. Helm aman dipakai.", "");
    }
    else if (text == "Status") {
      if (isArmed) {
        bot.sendMessage(chat_id, "Status: AKTIF 🔒", "");
      } else {
        bot.sendMessage(chat_id, "Status: MATI 🔓", "");
      }
    }
  }
}

// ==========================================
// SETUP (DIJALANKAN SEKALI SAAT BOOT)
// ==========================================
void setup() {
  Serial.begin(115200);
  
  pinMode(vibPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW); 

  client.setInsecure(); 

  Serial.print("Menghubungkan ke WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Berhasil Terhubung!");
  
  bot.sendMessage(CHAT_ID, "🚀 Sistem Pengaman Helm (Versi Getar & Buzzer) sudah menyala!", "");
}

// ==========================================
// LOOP (DIJALANKAN TERUS MENERUS)
// ==========================================
void loop() {
  // 1. Terima perintah dari Telegram
  if (millis() - lastTimeBotRan > botRequestDelay) {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    while (numNewMessages) {
      handleNewMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    lastTimeBotRan = millis();
  }

  // 2. Logika Utama Pengaman Helm (Anti-Tukang Parkir)
  if (isArmed && !alarmTriggered) {
    int currentVibState = digitalRead(vibPin); // Membaca getaran (HIGH jika bergetar)
    
    // JIKA SEDANG MODE PANTAU NORMAL & ADA GETARAN PERTAMA
    if (!isDetecting && currentVibState == HIGH) {
      isDetecting = true;
      detectStartTime = millis();
      vibrationCount = 1;
      lastVibState = currentVibState;
    } 
    
    // JIKA SEDANG DALAM MASA OBSERVASI 3 DETIK
    else if (isDetecting) {
      // Hitung setiap denyutan getaran yang terjadi
      if (currentVibState == HIGH && lastVibState == LOW) {
        vibrationCount++;
      }
      lastVibState = currentVibState;

      // Setelah 3 detik berlalu, ambil keputusan!
      if (millis() - detectStartTime >= 3000) {
        
        // Sesuaikan angka '3' di bawah ini dengan sensitivitas yang kamu mau.
        // Makin besar angkanya, sistem makin cuek sama senggolan ringan.
        if (vibrationCount >= 4) { 
          alarmTriggered = true;           
          isDetecting = false;
          digitalWrite(buzzerPin, HIGH); // BUNYIKAN ALARM DI LOKASI!
          bot.sendMessage(CHAT_ID, "🚨 BAHAYA! Helm TERINDEKS DICURI!\n(Getaran kasar & terus-menerus)", "");
        } 
        else {
          // Kalau cuma bergetar 1-2 kali lalu diam
          bot.sendMessage(CHAT_ID, "⚠️ PERINGATAN: Helm tersenggol atau dipindahkan.", "");
          isDetecting = false; // Kembali ke mode pantau normal
        }
      }
    }
    delay(50); // Debounce ringan agar pembacaan sensor lebih stabil
  }
}