// 03-thingspeak-teljar: Send 1, 2, 3 ... til ThingSpeak, utan temperatursensor.
//
// Ein enkel test av heile vegen Arduino -> mobilnettet -> ThingSpeak.
// Kvar sending får neste tal, så du ser lett i grafen om nokre sendingar
// forsvann på vegen (då manglar det tal).
//
// Skrivenøkkelen (Write API Key) skriv du inn i fana arduino_secrets.h.
//
// Krev biblioteket "MKRNB".

#include <MKRNB.h>
#include "arduino_secrets.h"

const char APN[] = "telenor.iot";
const char PINKODE[] = SECRET_PINKODE;
const char SKRIVENOKKEL[] = SECRET_SKRIVENOKKEL;
const char TJENAR[] = "api.thingspeak.com";

// Kor ofte vi sender. Kvar sending brukar om lag 1,5 kB av datakvoten.
// Kvart minutt = ca. 90 kB i timen. Ikkje la det stå på lenge!
// ThingSpeak tek ikkje imot meir enn éi måling kvart 15. sekund.
const unsigned long INTERVALL_MS = 60UL * 1000UL;  // 1 minutt

NB nbAccess;
GPRS gprs;
NBClient klient;

int tal = 1;  // talet vi sender neste gong

void setup() {
  Serial.begin(9600);
  while (!Serial && millis() < 5000) {
  }
  pinMode(LED_BUILTIN, OUTPUT);

  koplaTilMobilnettet();
}

void loop() {
  // Mista vi nettet sidan sist? Då koplar vi til på nytt.
  if (!nbAccess.isAccessAlive()) {
    Serial.println("Mista mobilnettet.");
    koplaTilMobilnettet();
  }

  Serial.print("Sender talet ");
  Serial.println(tal);

  if (sendTilThingSpeak(tal)) {
    tal++;  // berre gå vidare til neste tal når sendinga gjekk bra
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

// Sender eitt tal. Svarar true viss ThingSpeak tok imot det.
bool sendTilThingSpeak(int verdi) {
  if (!klient.connect(TJENAR, 80)) {
    Serial.println("Fekk ikkje kontakt med ThingSpeak.");
    return false;
  }

  // Ein HTTP-førespurnad, t.d.:
  //   GET /update?api_key=ABC123&field1=3 HTTP/1.1
  klient.print("GET /update?api_key=");
  klient.print(SKRIVENOKKEL);
  klient.print("&field1=");
  klient.print(verdi);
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
    Serial.print("ThingSpeak lagra talet som nr. ");
    Serial.println(nummer);
    return true;
  }
  Serial.println("ThingSpeak avviste sendinga. Feil skrivenøkkel, eller sende vi for tett?");
  return false;
}
