// 02-thingspeak: Mål temperaturen og send han til ThingSpeak over mobilnettet.
//
// ThingSpeak lagrar kvar måling saman med tidspunktet ho kom fram, og
// lagar ein graf du kan sjå i nettlesaren. Arduinoen treng altså inga klokke.
//
// Koplinga er den same som i del 1 (DATA på pinne 2, 4,7 kΩ mellom DATA og VCC).
// I tillegg: antenne, SIM-kort og LiPo-batteri.
//
// Skrivenøkkelen (Write API Key) skriv du inn i fana arduino_secrets.h.
//
// Krev biblioteka "MKRNB", "OneWire" og "DallasTemperature".

#include <MKRNB.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "arduino_secrets.h"

const char APN[] = "telenor.iot";
const char PINKODE[] = SECRET_PINKODE;
const char SKRIVENOKKEL[] = SECRET_SKRIVENOKKEL;
const char TJENAR[] = "api.thingspeak.com";

// Kor ofte vi sender. Kvar sending brukar om lag 1,5 kB av datakvoten (sjå README.md).
// ThingSpeak tek ikkje imot meir enn éi måling kvart 15. sekund.
const unsigned long INTERVALL_MS = 15UL * 60UL * 1000UL;  // 15 minutt

const int SENSOR_PINNE = 2;

OneWire oneWire(SENSOR_PINNE);
DallasTemperature sensorar(&oneWire);

NB nbAccess;
GPRS gprs;
NBClient klient;

int antalSendt = 0;

void setup() {
  Serial.begin(9600);
  while (!Serial && millis() < 5000) {
  }
  pinMode(LED_BUILTIN, OUTPUT);
  sensorar.begin();

  koplaTilMobilnettet();
}

void loop() {
  sensorar.requestTemperatures();
  float temperatur = sensorar.getTempCByIndex(0);
  Serial.print("Temperatur: ");
  Serial.println(temperatur, 2);

  // Mista vi nettet sidan sist? Då koplar vi til på nytt.
  if (!nbAccess.isAccessAlive()) {
    Serial.println("Mista mobilnettet.");
    koplaTilMobilnettet();
  }

  if (sendTilThingSpeak(temperatur)) {
    antalSendt++;
    Serial.print("Sendt ");
    Serial.print(antalSendt);
    Serial.print(" målingar sidan start, ca. ");
    Serial.print(antalSendt * 1.5, 0);
    Serial.println(" kB av datakvoten.");
  }

  delay(INTERVALL_MS);
}

void koplaTilMobilnettet() {
  Serial.println("Koplar til mobilnettet. Første gong kan dette ta 1-5 minutt ...");
  digitalWrite(LED_BUILTIN, HIGH);  // lampa lyser medan vi koplar til

  while (true) {
    if (nbAccess.begin(PINKODE, APN) == NB_READY && gprs.attachGPRS() == GPRS_READY) {
      Serial.println("Kopla til!");
      digitalWrite(LED_BUILTIN, LOW);
      return;
    }
    Serial.println("Fekk ikkje kontakt. Prøver igjen om 10 sekund ...");
    delay(10000);
  }
}

// Sender éi måling. Svarar true viss ThingSpeak tok imot ho.
bool sendTilThingSpeak(float temperatur) {
  if (!klient.connect(TJENAR, 80)) {
    Serial.println("Fekk ikkje kontakt med ThingSpeak.");
    return false;
  }

  // Ein HTTP-førespurnad, t.d.:
  //   GET /update?api_key=ABC123&field1=21.44 HTTP/1.1
  klient.print("GET /update?api_key=");
  klient.print(SKRIVENOKKEL);
  klient.print("&field1=");
  klient.print(temperatur, 2);
  klient.println(" HTTP/1.1");
  klient.print("Host: ");
  klient.println(TJENAR);
  klient.println("Connection: close");
  klient.println();

  // Les svaret. Den siste linja er nummeret målinga fekk i kanalen,
  // eller 0 viss ThingSpeak avviste ho.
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

  long nummer = linje.toInt();
  if (nummer > 0) {
    Serial.print("ThingSpeak lagra målinga som nr. ");
    Serial.println(nummer);
    return true;
  }
  Serial.println("ThingSpeak avviste målinga. Feil skrivenøkkel, eller sende vi for tett?");
  return false;
}
