# Del 4: Send målingar over mobilnettet til ThingSpeak

I del 3 lagra Arduinoen målingane på eit SD-kort, og du måtte hente kortet for å sjå dataa. No skal Arduinoen sende målingane **over mobilnettet** til nettenesta **ThingSpeak**. Der kan du følgje med på grafen frå kva som helst nettlesar, medan målinga held på.

```text
┌──────────────┐  mobilnettet   ┌────────────────┐   nettlesar   ┌──────────────────┐
│   Arduino    │ ─────────────▶ │   ThingSpeak   │ ────────────▶ │ graf på nettet   │
│  "21.44"     │  NB-IoT/LTE-M  │ lagrar + tid   │               │ CSV til Pandas   │
└──────────────┘                └────────────────┘               └──────────────────┘
```

MKR NB 1500 har eit innebygd modem for **NB-IoT** og **LTE-M**. Det er to variantar av 4G som er laga for sensorar: dei sender lite data, rekk langt og brukar lite straum. Vanlege mobiltelefonar brukar andre delar av nettet.

Ein bonus: ThingSpeak skriv på **tidspunktet** kvar måling kom fram. Arduinoen treng altså inga klokke, og du slepp å rekne om frå «sekund sidan start» som i del 3.

---

## Viktig: Datakvoten er liten

SIM-korta har abonnementet **Telenor IoT Sensor**, med berre **1 MB data** inkludert. Kvar sending til ThingSpeak brukar om lag **1,5 kB** (førespurnaden, svaret frå ThingSpeak og litt ekstra for å setje opp tilkoplinga). Derfor må du tenkje deg om når du vel kor ofte Arduinoen skal sende:

| Intervall | Sendingar per døgn | Data per døgn | 1 MB varer i om lag |
|---|---|---|---|
| kvart minutt | 1440 | 2,1 MB | 11 timar |
| kvart 5. minutt | 288 | 430 kB | 2,5 døgn |
| **kvart 15. minutt** (standard) | 96 | 145 kB | 1 veke |
| kvar time | 24 | 36 kB | 4 veker |

> **Tips:** Test med kort intervall i nokre minutt, og set det opp att før du lèt loggaren stå lenge. Treng du både mange målingar *og* lang tid, kan du kombinere med SD-kortet frå del 3: lagre alt på kortet, og send berre kvar 15. måling til ThingSpeak.

---

## Utstyr

- Arduino MKR NB 1500 med DS18B20 kopla som i [del 1](../1-oppsett-og-maling/) (DATA på **pinne 2**)
- **Antenne** (følgjer med kortet)
- **SIM-kort** (mikro-SIM) frå Telenor
- **USB-kabel** til datamaskina. Det er nok straum til å teste og sende.
- *Valfritt:* **LiPo-batteri** (3,7 V, JST-plugg, helst 1500 mAh eller meir), viss Arduinoen skal stå utan PC

> **Treng eg batteri?** Nei, USB frå datamaskina er nok i dei fleste tilfelle. Modemet trekkjer kortvarig mykje straum når det sender, så på ein svak USB-port (t.d. gjennom ein hub eller ein skjerm) kan kortet starte på nytt. Då hjelper det å kople til eit batteri i tillegg. Med både batteri og USB blir batteriet lada samtidig.

---

## Steg 1: Installer MKRNB-biblioteket

I Arduino IDE: **Library Manager** → søk etter `MKRNB` → installer **MKRNB** av *Arduino*.

## Steg 2: Set saman maskinvara

1. **Ta ut straumen** (USB, og batteri viss du har) før du set inn SIM-kortet.
2. Skyv SIM-kortet inn i holdaren på undersida av kortet. Det skrå hjørnet skal peike same veg som teikninga på holdaren.
3. Skru antenna på den vesle gullkontakten. Ho knepp på plass med eit lite klikk.
4. *Valfritt:* Kople LiPo-batteriet til den kvite batterikontakten. **Sjekk polariteten først:** Den raude leidningen skal til `+` på kortet. Batteri frå ulike produsentar kan ha leidningane i motsett rekkjefølgje i pluggen, og då kan kortet bli øydelagt.
5. Kople til USB-kabelen.

## Steg 3: Test mobilnettet

1. Opne [`arduino/01-test-mobilnett/01-test-mobilnett.ino`](arduino/01-test-mobilnett/01-test-mobilnett.ino) og trykk **Upload**.
2. Opne Serial Monitor. **Første tilkopling kan ta fleire minutt**, fordi modemet må leite etter nettet. Ver tolmodig.
3. Går alt bra, ser du noko slikt:

   ```text
   IMEI (modemet):    352753090123456
   ICCID (SIM-kortet): 8947080012345678901
   Kopla til mobilnettet etter 74 sekund.
   Operatør:          Telenor
   Signalstyrke:      17 (0-31, høgare er betre, 99 = ukjend)
   IP-adresse:        10.123.45.67
   Klokka (UTC):      2026-12-03 08:15:02
   OK! Arduinoen kjem seg ut på Internett.
   ```

Neste gong går tilkoplinga som regel mykje fortare.

## Steg 4: Lag ein kanal i ThingSpeak

1. Gå til <https://thingspeak.mathworks.com> og lag ein gratis konto (**Sign Up**). Kontoen er ein MathWorks-konto.
2. Vel **Channels → My Channels → New Channel**.
3. Gi kanalen eit namn, t.d. `Temperatur gruppe 3`. Skriv `temperatur` i **Field 1**. La dei andre felta stå tomme.
4. Trykk **Save Channel** nedst.
5. Gå til fana **API Keys** og kopier **Write API Key**. Den treng Arduinoen for å få lov til å skrive i kanalen.
6. Vil du at andre (t.d. læraren) skal sjå grafen utan å logge inn? Gå til fana **Sharing** og vel *Share channel view with everyone*.

## Steg 5: Send målingar

1. Opne [`arduino/02-thingspeak/02-thingspeak.ino`](arduino/02-thingspeak/02-thingspeak.ino).
2. Klikk på fana **arduino_secrets.h** øvst i Arduino IDE, og lim inn skrivenøkkelen:

   ```cpp
   #define SECRET_SKRIVENOKKEL "ABCD1234EFGH5678"
   ```

3. Vel kor ofte Arduinoen skal sende (`INTERVALL_MS`). Sjå tabellen over datakvoten!
4. Trykk **Upload** og opne Serial Monitor:

   ```text
   Koplar til mobilnettet. Første gong kan dette ta 1-5 minutt ...
   Kopla til!
   Temperatur: 21.44
   ThingSpeak lagra målinga som nr. 1
   Sendt 1 målingar sidan start, ca. 2 kB av datakvoten.
   ```

5. Gå til kanalen din i ThingSpeak, fana **Private View** (eller **Public View**). Grafen oppdaterer seg sjølv når nye målingar kjem.

Den gule lampa lyser medan Arduinoen koplar seg til nettet.

### Når loggaren skal stå åleine

Arduinoen treng ikkje PC. Ein vanleg USB-lader (mobillader) fungerer like bra. Utan straumuttak kan du bruke ein powerbank eller eit LiPo-batteri. Modemet er på heile tida, så eit batteri held ikkje evig. Kor lenge det varer, avheng mellom anna av dekninga. Test det før du set i gang eit langt forsøk.

### Korleis fungerer sendinga?

Arduinoen sender ein heilt vanleg **HTTP-førespurnad**, akkurat som ein nettlesar gjer når du opnar ei nettside:

```text
GET /update?api_key=ABCD1234EFGH5678&field1=21.44 HTTP/1.1
Host: api.thingspeak.com
```

ThingSpeak svarar med nummeret målinga fekk i kanalen (`1`, `2`, `3` ...), eller `0` viss noko var feil.

Du kan prøve det same sjølv: Lim inn `https://api.thingspeak.com/update?api_key=DIN_NØKKEL&field1=99` i adressefeltet i nettlesaren. Då dukkar det opp ein ny verdi på 99 i grafen.

<details>
<summary>For dei spesielt interesserte: Kvifor HTTP og ikkje HTTPS?</summary>

Adressa startar med `http://`, ikkje `https://`. Det betyr at førespurnaden **ikkje er kryptert**. Nokon som kunne lytte på mobilnettet, kunne sett skrivenøkkelen og temperaturen.

Vi brukar likevel HTTP fordi kryptering (TLS) krev at Arduinoen og tenaren utvekslar sertifikat før kvar sending. Det kostar fleire kilobyte, og datakvoten vår er berre 1 MB. For ein temperaturlogg i skulen er det ein akseptabel risiko, men det hadde ikkje vore greitt for til dømes helsedata eller passord.

Kva andre avvegingar mellom tryggleik, kostnad og straumforbruk må ein gjere når ein lagar IoT-produkt?

</details>

---

## Analyser dataa

ThingSpeak kan lage grafar sjølv, men vil du gjere eigne analysar, hentar du dataa inn i Pandas.

1. Opne mappa `mkr/4-mobilnett-og-thingspeak` i VS Code og lag eit virtuelt miljø som i [del 2](../2-csv-og-dataanalyse/#steg-5-lag-eit-python-miljø-og-installer-bibliotek) (`pandas`, `matplotlib` og `ipykernel`).
2. Opne [`analyser-thingspeak.ipynb`](analyser-thingspeak.ipynb). Notatboka viser korleis du:
   - hentar CSV-fila rett frå ThingSpeak med `pd.read_csv`
   - gjer om UTC-tid til norsk tid
   - fjernar DS18B20-feilverdiane −127 og 85
   - finn **hol** i dataa, der Arduinoen var utan nett
   - finn kaldaste og varmaste tidspunkt kvart døgn
3. Byt ut filnamnet med adressa til din eigen kanal. Før du har eigne data, kan du bruke den **simulerte** fila `eksempeldata/thingspeak-eksempel.csv`.

Du kan òg laste ned CSV-fila manuelt: fana **Data Import / Export → Export recent data**.

---

## Forslag til forsøk

| Forsøk | Spørsmål du kan undersøkje |
|---|---|
| **Ute over fleire døgn** | Når er det kaldast og varmast? Samanlikn med ein målestasjon på <https://seklima.met.no>. Kor stor er skilnaden, og kvifor? |
| **Fleire grupper, fleire stader** | Set loggarar på ulike stader (nord- og sørvegg, inne og ute, sjø og land). Kva stad endrar seg mest gjennom døgnet? |
| **Dekning** | Kor godt er signalet ulike stader på skulen? Kvar blir det hol i dataa? |
| **Datakvote** | Kor mykje data brukar ei sending eigentleg? Samanlikn talet på sendingar med forbruket på SIM-kortet (spør læraren). |

### Spørsmål til refleksjon

1. Kva er fordelane og ulempene med å sende data over mobilnettet, samanlikna med SD-kortet i del 3?
2. Kva skjer med målingane når Arduinoen ikkje har dekning? Korleis kunne du unngått å miste dei?
3. Korleis påverkar valet av måleintervall både datakvoten, batteriet og kor godt du kan sjå endringar?
4. ThingSpeak lagrar tidspunktet målinga **kom fram**, ikkje når ho vart **gjort**. Når kan det bli eit problem?
5. Dataa dine ligg no på ein tenar i USA som eit amerikansk selskap eig. Spelar det noka rolle for temperaturmålingar? Kva om det var andre typar data?

---

## Feilsøking

| Problem | Løysing |
|---|---|
| `Fekk ikkje kontakt med modemet` | Modemet svarar ikkje i det heile, så SIM-kort og dekning spelar ingen rolle enno. Sjekk at **Tools → Board** er *Arduino MKR NB 1500*. Ta ut USB (og batteri) i 10 sekund, og prøv igjen. Prøv ein annan USB-kabel eller -port. Hjelper ikkje det, sjå neste rad. |
| Ingenting skjer i `ChooseRadioAccessTechnology` eller andre MKRNB-eksempel | Dei står og ventar på svar frå modemet, utan å skrive noko. Same årsak som raden over. Test modemet direkte: **File → Examples → MKRNB → Tools → SerialSARAPassthrough**, last opp, opne Serial Monitor (115200 baud, *Both NL & CR*), vent 10 sekund og skriv `AT`. Svarar modemet `OK`, er det i orden. Kjem det ikkje noko svar, prøv eit anna MKR-kort. Fungerer det, er modemet på det første kortet øydelagt eller låst. |
| Kortet startar på nytt med `Startar modemet ...` om og om igjen | For lite straum når modemet slår seg på. Kople USB-kabelen direkte i datamaskina (ikkje via hub eller skjerm), eller kople til eit lada LiPo-batteri i tillegg. |
| Står lenge på `Koplar til mobilnettet ...` | Første gong kan det ta opptil 5 minutt. Sjekk at antenna sit godt, og prøv nærare eit vindauge. |
| `Kom ikkje inn på mobilnettet` | Sit SIM-kortet rett veg? Er SIM-kortet aktivert (spør læraren)? Har SIM-kortet PIN-kode, må han inn i `PINKODE`. |
| `Kom på mobilnettet, men fekk ikkje dataforbindelse` | Sjekk at `APN` er nøyaktig `telenor.iot`. |
| Kortet startar på nytt av seg sjølv | For lite straum. Prøv ein annan USB-port eller -lader, eller kople til eit lada LiPo-batteri i tillegg. |
| Signalstyrke under 10 eller 99 | Dårleg dekning. Flytt loggaren, eller prøv nærare eit vindauge. |
| Tilkoplinga tek lang tid kvar gong | Modemet prøver både LTE-M og NB-IoT. Køyr **File → Examples → MKRNB → Tools → ChooseRadioAccessTechnology**, opne Serial Monitor (115200 baud) og vel `0` (berre LTE-M). Prøv `1` (berre NB-IoT) viss det ikkje hjelper. Valet blir lagra i modemet. |
| `ThingSpeak avviste målinga` | Feil skrivenøkkel (bruk **Write**, ikkje Read API Key), eller to sendingar med under 15 sekund imellom. |
| `Fekk ikkje kontakt med ThingSpeak` | Køyr testskissa på nytt og sjekk at du kjem ut på Internett. |
| Grafen i ThingSpeak er tom | Trykk på oppdater i nettlesaren. Er du på rett kanal? Står det `lagra målinga som nr. ...` i Serial Monitor? |
| Notatboka finn ikkje kanalen | Er kanalen privat, må du leggje til `&api_key=` med **Read API Key**. Sjekk Channel ID. |

---

## For læraren

- **SIM-korta:** Telenor *IoT Sensor*. Berre NB-IoT og LTE-M (ikkje 2G/4G/5G), ikkje tale eller SMS. APN `telenor.iot`. 1 MB data er inkludert. Abonnementet blir ikkje fakturert før kortet er teke i bruk (gjeld dei første 12 månadene). Sjekk kva overforbruk kostar, og om du kan sjå forbruket per kort.
- **ThingSpeak:** Gratiskontoen gir inntil 4 kanalar og 3 millionar meldingar i året, og krev minst 15 sekund mellom kvar sending til ein kanal. Kvar gruppe kan ha eigen konto, eller læraren kan lage kanalane og dele ut skrivenøklane (maks 4 per konto).
- Ingen personopplysningar blir sende frå Arduinoen, berre temperaturar. Elevane som lagar konto, gir MathWorks namn og e-postadresse.

---

**Førre del:** [Del 3: Logg eigne målingar til CSV](../3-logging-til-csv/) · **Neste del:** [Del 5: Komplett loggar](../5-komplett-loggar/)
