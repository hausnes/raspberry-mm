// komplett-loggar: Temperatur til SD-kort OG ThingSpeak.
//
// - Måler kvart minutt og lagrar ALLE målingane på SD-kortet (backup).
// - Sender til ThingSpeak kvart 5. minutt. Begge intervalla kan du endre under.
// - Er SD-kortet borte eller fullt, held han fram med å sende til ThingSpeak.
// - Hentar klokka frå mobilnettet, så CSV-fila får ekte tidspunkt (UTC).
// - Mistar Arduinoen nettet, held han fram med å lagre på SD-kortet.
//
// Kopling: DS18B20 som i del 1 (DATA på pinne 2), MKR MEM Shield (SD-kort),
// antenne og SIM-kort. Skrivenøkkelen skriv du i fana arduino_secrets.h.
//
// Krev biblioteka "MKRNB", "OneWire", "DallasTemperature" og "SD".

#include <MKRNB.h>
#include <SPI.h>
#include <SD.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <time.h>
#include "arduino_secrets.h"

// ---------- Innstillingar ----------
const unsigned long MAL_KVART_SEKUND = 60;        // mål og lagre på SD-kortet kvart minutt
const unsigned long SEND_KVART_SEKUND = 5 * 60;   // send til ThingSpeak kvart 5. minutt
// ThingSpeak tek imot høgst éi måling kvart 15. sekund.
// Kvar sending brukar om lag 1,5 kB: kvart 5. minutt = ca. 430 kB i døgnet.

const char APN[] = "telenor.iot";
const char PINKODE[] = SECRET_PINKODE;
const char SKRIVENOKKEL[] = SECRET_SKRIVENOKKEL;
const char TJENAR[] = "api.thingspeak.com";

const int SENSOR_PINNE = 2;
const int SD_CS_PINNE = 4;  // MKR MEM Shield
// -----------------------------------

OneWire oneWire(SENSOR_PINNE);
DallasTemperature sensorar(&oneWire);

NB nbAccess;
GPRS gprs;
NBClient klient;

char filnamn[] = "LOGG00.CSV";
unsigned long starttid = 0;  // Unix-tid (sekund sidan 1970) då millis() var 0. 0 = ukjend.
unsigned long sistSendt = 0;   // millis() ved siste sending
bool forsteSending = true;
bool sdOk = false;

void setup() {
  Serial.begin(9600);
  while (!Serial && millis() < 5000) {
  }
  pinMode(LED_BUILTIN, OUTPUT);
  sensorar.begin();

  startSdKort();
  koplaTilMobilnettet();
}

void loop() {
  sensorar.requestTemperatures();
  float temperatur = sensorar.getTempCByIndex(0);

  char tid[25];
  lagTidspunkt(tid, sizeof(tid));
  lagreTilSd(tid, temperatur);

  Serial.print(tid);
  Serial.print("  ");
  Serial.println(temperatur, 2);

  // Første måling blir sendt med ein gong, deretter kvar SEND_KVART_SEKUND.
  if (forsteSending || millis() - sistSendt >= SEND_KVART_SEKUND * 1000UL) {
    forsteSending = false;
    sistSendt = millis();
    if (!nbAccess.isAccessAlive()) {
      Serial.println("Ikkje kopla til mobilnettet. Prøver på nytt ...");
      koplaTilMobilnettet();
    }
    sendTilThingSpeak(temperatur);
  }

  delay(MAL_KVART_SEKUND * 1000UL);
}

// ---------- SD-kort ----------

void startSdKort() {
  if (!SD.begin(SD_CS_PINNE)) {
    Serial.println("FEIL: Fann ikkje SD-kortet. Sender berre til ThingSpeak.");
    blinkFeil();
    return;
  }

  // Finn første ledige filnamn: LOGG00.CSV, LOGG01.CSV, ... LOGG99.CSV
  for (int i = 0; i < 100; i++) {
    filnamn[4] = '0' + i / 10;
    filnamn[5] = '0' + i % 10;
    if (!SD.exists(filnamn)) {
      break;
    }
  }

  File fil = SD.open(filnamn, FILE_WRITE);
  if (!fil) {
    Serial.println("FEIL: Klarte ikkje å lage fila. Sender berre til ThingSpeak.");
    blinkFeil();
    return;
  }
  fil.println("tid_utc,sekund,temperatur");
  fil.close();
  sdOk = true;

  Serial.print("Loggar til ");
  Serial.println(filnamn);
}

void lagreTilSd(const char* tid, float temperatur) {
  if (!sdOk) {
    return;
  }
  File fil = SD.open(filnamn, FILE_WRITE);
  if (!fil) {
    Serial.println("FEIL: Klarte ikkje å skrive til SD-kortet!");
    blinkFeil();
    return;
  }
  fil.print(tid);
  fil.print(",");
  fil.print(millis() / 1000);
  fil.print(",");
  fil.println(temperatur, 2);
  fil.close();

  // eitt kort blink = målinga er lagra
  digitalWrite(LED_BUILTIN, HIGH);
  delay(50);
  digitalWrite(LED_BUILTIN, LOW);
}

// Blinkar fort 10 gonger, så du ser utan PC at SD-kortet ikkje fungerer.
void blinkFeil() {
  for (int i = 0; i < 10; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);
    delay(100);
  }
}

// ---------- Klokke ----------

// Skriv t.d. "2026-12-03T08:15:02Z". Tom tekst viss vi ikkje veit klokka enno.
void lagTidspunkt(char* tekst, int storleik) {
  if (starttid == 0) {
    tekst[0] = '\0';
    return;
  }
  time_t no = starttid + millis() / 1000;
  strftime(tekst, storleik, "%Y-%m-%dT%H:%M:%SZ", gmtime(&no));
}

// ---------- Mobilnett og ThingSpeak ----------

// Prøver éin gong. Går det ikkje, held vi fram med SD-kortet og prøver igjen seinare.
void koplaTilMobilnettet() {
  Serial.println("Koplar til mobilnettet. Første gong kan dette ta 1-5 minutt ...");
  digitalWrite(LED_BUILTIN, HIGH);

  if (nbAccess.begin(PINKODE, APN) == NB_READY && gprs.attachGPRS() == GPRS_READY) {
    Serial.println("Kopla til!");
    unsigned long unixtid = nbAccess.getTime();
    if (unixtid > 1700000000UL) {  // ser klokka fornuftig ut (etter 2023)?
      starttid = unixtid - millis() / 1000;
    }
  } else {
    Serial.println("Fekk ikkje kontakt. Lagrar berre på SD-kortet til neste forsøk.");
  }

  digitalWrite(LED_BUILTIN, LOW);
}

bool sendTilThingSpeak(float temperatur) {
  if (!klient.connect(TJENAR, 80)) {
    Serial.println("Fekk ikkje kontakt med ThingSpeak.");
    return false;
  }

  klient.print("GET /update?api_key=");
  klient.print(SKRIVENOKKEL);
  klient.print("&field1=");
  klient.print(temperatur, 2);
  klient.println(" HTTP/1.1");
  klient.print("Host: ");
  klient.println(TJENAR);
  klient.println("Connection: close");
  klient.println();

  // Den siste linja i svaret er nummeret målinga fekk, eller 0 viss ho vart avvist.
  String linje = "";
  unsigned long start = millis();
  while ((klient.connected() || klient.available()) && millis() - start < 20000) {
    if (klient.available()) {
      char teikn = klient.read();
      if (teikn == '\n') {
        linje = "";
      } else if (teikn != '\r') {
        linje += teikn;
      }
    }
  }
  klient.stop();

  if (linje.toInt() > 0) {
    Serial.print("Sendt til ThingSpeak som nr. ");
    Serial.println(linje);
    return true;
  }
  Serial.println("ThingSpeak avviste målinga. Feil skrivenøkkel?");
  return false;
}
