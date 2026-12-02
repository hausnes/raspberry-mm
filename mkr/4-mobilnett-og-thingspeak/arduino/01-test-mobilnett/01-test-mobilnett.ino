// 01-test-mobilnett: Sjekk at SIM-kortet og mobilnettet fungerer.
//
// Skissa koplar seg til mobilnettet og skriv ut:
//   - IMEI (nummeret til modemet) og ICCID (nummeret til SIM-kortet)
//   - kva operatør vi er kopla til, og kor sterkt signalet er
//   - IP-adressa vi har fått
//   - kva klokka er, henta frå mobilnettet
// Til slutt prøver ho å opne ei tilkopling til ThingSpeak, utan å sende noko.
//
// Før du startar:
//   - Skru antenna fast på MKR-kortet.
//   - Set inn SIM-kortet (mikro-SIM) i holdaren under kortet.
//   - USB frå datamaskina er nok straum. Startar kortet på nytt av seg sjølv,
//     prøv ein annan USB-port, eller kople til eit LiPo-batteri i tillegg.
//
// Krev biblioteket "MKRNB" (installer via Library Manager).

#include <MKRNB.h>
#include <time.h>

const char APN[] = "telenor.iot";  // APN for IoT-abonnementet frå Telenor
const char PINKODE[] = "";         // tom viss SIM-kortet ikkje har PIN-kode

NB nbAccess;
GPRS gprs;
NBModem modem;
NBScanner skannar;
NBClient klient;

void setup() {
  Serial.begin(9600);
  while (!Serial && millis() < 5000) {
  }

  Serial.println("Startar modemet ...");
  if (modem.begin()) {
    Serial.print("IMEI (modemet):    ");
    Serial.println(modem.getIMEI());
    Serial.print("ICCID (SIM-kortet): ");
    Serial.println(modem.getICCID());
  } else {
    // Svarar ikkje modemet, er det ingen vits i å prøve mobilnettet.
    Serial.println("FEIL: Fekk ikkje kontakt med modemet. Er rett kort valt under Tools -> Board?");
    Serial.println("Sjå feilsøkingstabellen i README.md.");
    return;
  }

  Serial.println();
  Serial.println("Koplar til mobilnettet. Første gong kan dette ta 1-5 minutt ...");
  unsigned long start = millis();

  if (nbAccess.begin(PINKODE, APN) != NB_READY) {
    Serial.println("FEIL: Kom ikkje inn på mobilnettet. Sjå feilsøkingstabellen i README.md.");
    return;
  }
  Serial.print("Kopla til mobilnettet etter ");
  Serial.print((millis() - start) / 1000);
  Serial.println(" sekund.");

  if (gprs.attachGPRS() != GPRS_READY) {
    Serial.println("FEIL: Kom på mobilnettet, men fekk ikkje dataforbindelse. Sjekk APN.");
    return;
  }

  Serial.print("Operatør:          ");
  Serial.println(skannar.getCurrentCarrier());
  Serial.print("Signalstyrke:      ");
  Serial.print(skannar.getSignalStrength());
  Serial.println(" (0-31, høgare er betre, 99 = ukjend)");
  Serial.print("IP-adresse:        ");
  Serial.println(gprs.getIPAddress());

  time_t tid = nbAccess.getTime();
  char tekst[25];
  strftime(tekst, sizeof(tekst), "%Y-%m-%d %H:%M:%S", gmtime(&tid));
  Serial.print("Klokka (UTC):      ");
  Serial.println(tekst);

  Serial.println();
  Serial.println("Prøver å nå api.thingspeak.com ...");
  if (klient.connect("api.thingspeak.com", 80)) {
    Serial.println("OK! Arduinoen kjem seg ut på Internett.");
    klient.stop();
  } else {
    Serial.println("FEIL: Fekk ikkje kontakt med ThingSpeak.");
  }
}

void loop() {
}
