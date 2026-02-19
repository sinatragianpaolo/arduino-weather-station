# 🌤️ Arduino Weather Station

Stazione meteo solare autonoma basata su **Arduino Nano ESP32**.
Legge temperatura, umidità e qualità dell'aria, aggiorna un display e-ink e invia una notifica Telegram ogni ora. Alimentata da pannelli solari e batterie 14500 con gestione energetica integrata.

---

## 🛒 Hardware

| Componente | Descrizione | Link |
|---|---|---|
| 🧠 Arduino Nano ESP32 | Microcontrollore principale (ESP32-S3, WiFi integrato) | [Amazon](https://bit.ly/4dbRlEE) |
| ⚡ Scheda gestione energetica | Regolatore di carica solare + protezione batteria | [Amazon](https://amzn.to/4aPjeAO) |
| 🔋 Batterie 14500 | Celle Li-Ion 3.7V formato AA | [Amazon](https://amzn.to/3Uv3Qm1) |
| 🖥️ Display E-Ink GxGDEH0154D67 | Display 1.54" 200×200px bianco/nero, mantiene l'immagine senza corrente | [Amazon](https://amzn.to/49OtIyL) |
| 💨 Modulo MQ-135 | Sensore qualità dell'aria (CO₂/PPM) | [Amazon](https://amzn.to/3Uas8BI) |
| 🌡️ Modulo DHT11 | Sensore temperatura e umidità | [Amazon](https://amzn.to/4b226Id) |
| 🔌 Scheda estensione Arduino | Breakout per collegamento componenti | [Amazon](https://amzn.to/49V2TZL) |
| ☀️ Pannelli solari | Ricarica batterie tramite scheda di gestione | [Amazon](https://amzn.to/49Ph56w) |

---

## 🔌 Schema collegamenti (Pinout)

| Componente | Pin Arduino | GPIO (ESP32-S3) |
|---|---|---|
| E-Ink CS | D10 | GPIO21 |
| E-Ink DC | D9 | GPIO18 |
| E-Ink RST | D8 | GPIO17 |
| E-Ink BUSY | D7 | GPIO10 |
| E-Ink SCK | D13 | GPIO48 (SPI hardware) |
| E-Ink MOSI | D11 | GPIO38 (SPI hardware) |
| DHT11 DATA | D2 | GPIO5 |
| MQ-135 AOUT | A1 | GPIO2 |

---

## 📦 Librerie richieste

Installa dall'**Arduino IDE → Library Manager**:

| Libreria | Autore |
|---|---|
| `GxEPD` | ZinggJM |
| `DHT sensor library` | Adafruit |
| `MQ135` | GeorgK |
| `UniversalTelegramBot` | Brian Lough |

---

## ⚙️ Configurazione

### 1. 📶 Credenziali WiFi
Nel file `weather_station.ino` modifica:
```cpp
const char* ssid     = "nome-rete";
const char* password = "password-rete";
```

### 2. 🤖 Bot Telegram
1. Apri Telegram e cerca **@BotFather**
2. Invia `/newbot` e segui le istruzioni → ottieni il **BOTToken**
3. Cerca **@userinfobot** e invia `/start` → ottieni il **CHAT_ID**
4. Inseriscili nel codice:
```cpp
#define BOTToken "il-tuo-token"
#define CHAT_ID  "il-tuo-chat-id"
```

### 3. 🖼️ File bitmap.h
Il file `bitmap.h` contiene i dati delle immagini visualizzate al primo avvio (`logo`) e come sfondo della GUI (`gui`). Per crearlo:

1. Prepara due immagini **200×200px in bianco e nero** (PNG o BMP)
2. Vai su [image2cpp](https://javl.github.io/image2cpp/)
3. Carica l'immagine → imposta **Canvas size: 200×200**, **Output format: Arduino code**
4. Clicca **Generate code** e copia l'array generato
5. Crea il file `weather_station/bitmap.h` con questa struttura:

```cpp
#ifndef BITMAP_H
#define BITMAP_H

const unsigned char logo[] PROGMEM = {
  // incolla qui l'array generato per il logo
};

const unsigned char gui[] PROGMEM = {
  // incolla qui l'array generato per la GUI
};

#endif
```

---

## 🔄 Come funziona

### Ciclo operativo

```
☀️  Sveglia dal deep sleep
  ↓
🌡️  Lettura sensori (DHT11 + MQ135)
  ↓
🖥️  Aggiornamento display e-ink
  ↓
📲  Connessione WiFi → invio messaggio Telegram → disconnessione
  ↓
🔌  display.powerOff()
  ↓
😴  Deep sleep per 1 ora (~10µA)
```

### 🔋 Deep sleep e risparmio energetico

Il chip va in **deep sleep** tra una lettura e l'altra invece di usare `delay()`.
Questo riduce il consumo da ~150mA a ~10µA durante l'attesa, estendendo enormemente la durata delle batterie.

Il display e-ink mantiene l'immagine senza alimentazione: ideale per aggiornamenti poco frequenti.

La variabile `firstBoot` è salvata in **memoria RTC** (persiste attraverso il deep sleep) e permette di mostrare lo splash screen solo al primo avvio reale, non ad ogni sveglia.

### 📲 Messaggio Telegram
Ogni ora ricevi un messaggio con:
```
🌡 23.4°C
💧 61%
💨 412 PPM
```
Se il WiFi non è disponibile entro 15 secondi, la notifica viene saltata e il ciclo continua normalmente.

---

## 📁 Struttura progetto

```
arduino-weather-station/
├── README.md
└── weather_station/
    ├── weather_station.ino   ← codice principale
    └── bitmap.h              ← immagini e-ink (da creare, vedi sopra)
```
