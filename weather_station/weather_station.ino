// ─── E-INK ───────────────────────────────────────────────────────────────────
#include <GxEPD.h>
#include <GxIO/GxIO_SPI/GxIO_SPI.h>
#include <GxIO/GxIO.h>
#include <GxGDEH0154D67/GxGDEH0154D67.h>

#include "bitmap.h"

#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>

// Arduino Nano ESP32 pin mapping (D-number → GPIO):
//   D10 → GPIO21 (CS)   D9 → GPIO18 (DC)   D8 → GPIO17 (RST)
//   D7  → GPIO10 (BUSY) D2 → GPIO5  (DHT)  A1 → GPIO2  (MQ135)
GxIO_Class io(SPI, 10, 9, 8);   // CS  DC  RST
GxEPD_Class display(io, 8, 7);  // RST BUSY


// ─── WIFI E TELEGRAM ──────────────────────────────────────────────────────────
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

const char* ssid     = "arduinooo";
const char* password = "arduinami";

#define BOTToken "xxxxx"   // <-- inserisci il token del tuo bot
#define CHAT_ID  "xxxxx"   // <-- inserisci il tuo chat ID

WiFiClientSecure client;
UniversalTelegramBot bot(BOTToken, client);


// ─── SENSORI ─────────────────────────────────────────────────────────────────
#include "DHT.h"
#include "MQ135.h"

MQ135 mq135_sensor(A1);
DHT dht(2, DHT11);

float t, h, PPM;


// ─── DEEP SLEEP ───────────────────────────────────────────────────────────────
// Sveglia ogni ora (in microsecondi)
#define SLEEP_DURATION_US (3600ULL * 1000000ULL)

// RTC_DATA_ATTR persiste attraverso il deep sleep (memoria RTC)
RTC_DATA_ATTR bool firstBoot = true;


// ─── SETUP ───────────────────────────────────────────────────────────────────
// Con deep sleep il chip si riavvia da setup() ad ogni sveglia.
// Loop() non viene mai raggiunto.
void setup() {
  Serial.begin(115200);

  display.init();
  display.setRotation(2);
  dht.begin();

  // Lo splash viene mostrato solo al primo avvio
  if (firstBoot) {
    splash();
    firstBoot = false;
  }

  lettura_sensori();
  stampa_valori();
  messaggio();

  // Spegni il display prima di dormire (risparmia energia)
  // L'e-ink mantiene l'immagine senza alimentazione
  display.powerOff();

  // Deep sleep per 1 ora (~10µA invece di ~150mA)
  esp_sleep_enable_timer_wakeup(SLEEP_DURATION_US);
  esp_deep_sleep_start();
}


// ─── LOOP ────────────────────────────────────────────────────────────────────
void loop() {
  // Non viene mai eseguito: il deep sleep riavvia da setup()
}


// ─── FUNZIONI ────────────────────────────────────────────────────────────────

void splash() {
  display.eraseDisplay();
  display.drawExampleBitmap(logo, 0, 0, 200, 200, GxEPD_BLACK);
  display.update();
  delay(3000);

  display.drawExampleBitmap(gui, 0, 0, 200, 200, GxEPD_BLACK);
  display.update();
}

void lettura_sensori() {
  t   = dht.readTemperature();
  h   = dht.readHumidity();
  PPM = mq135_sensor.getCorrectedPPM(t, h);
}

void stampa_valori() {
  display.setRotation(3);
  display.fillRect(65, 0, 135, 200, GxEPD_WHITE);

  display.setFont(&FreeSansBold24pt7b);
  display.setTextColor(GxEPD_BLACK);

  display.setCursor(65, 50);
  display.print(String(t, 1));

  display.setCursor(65, 115);
  display.print(String(h, 0) + "%");

  display.setCursor(65, 180);
  if (PPM > 100000) display.setFont(&FreeSansBold18pt7b);
  display.print(String(PPM, 0));

  display.update();
}

void messaggio() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  client.setCACert(TELEGRAM_CERTIFICATE_ROOT);

  // Attendi connessione (max 15 secondi)
  int tentativi = 0;
  while (WiFi.status() != WL_CONNECTED && tentativi < 30) {
    delay(500);
    Serial.print(".");
    tentativi++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connesso");
    bot.sendMessage(
      CHAT_ID,
      "\xf0\x9f\x8c\xa1 " + String(t, 1) + "°C\n"
      "\xf0\x9f\x92\xa7 " + String(h, 0) + "%\n"
      "\xf0\x9f\x92\xa8 " + String(PPM, 0) + " PPM"
    );
  } else {
    Serial.println("\nWiFi non disponibile, messaggio saltato");
  }

  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}
