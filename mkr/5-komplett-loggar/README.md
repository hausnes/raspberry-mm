# Del 5: Komplett loggar

Alt frå del 1, 3 og 4 i éi skisse: [`komplett-loggar/komplett-loggar.ino`](komplett-loggar/komplett-loggar.ino).

- Måler temperaturen **kvart minutt** og lagrar alle målingane på **SD-kortet**, som backup.
- Sender til **ThingSpeak** **kvart 5. minutt**.
- Manglar SD-kortet eller er det fullt, blinkar lampa fort, men Arduinoen held fram med å sende til ThingSpeak.
- Hentar klokka frå mobilnettet, så CSV-fila får **ekte tidspunkt**.
- Mistar Arduinoen nettet, lagrar han framleis på SD-kortet og prøver nettet på nytt ved neste sending.

**Utstyr:** Det same som i del 3 og del 4: DS18B20 på pinne 2, MKR MEM Shield med microSD-kort, antenne og SIM-kort.

**Før opplasting:** Lim inn skrivenøkkelen i fana `arduino_secrets.h`. Intervalla endrar du øvst i skissa, i sekund: `MAL_KVART_SEKUND` (måling og SD-kort) og `SEND_KVART_SEKUND` (ThingSpeak). Kvar sending brukar om lag 1,5 kB, så kvart 5. minutt blir om lag 430 kB i døgnet.

## CSV-fila på SD-kortet

```text
tid_utc,sekund,temperatur
2026-12-03T08:15:02Z,74,21.44
2026-12-03T08:16:02Z,134,21.50
```

- `tid_utc` er tom til Arduinoen har vore på nettet éin gong. Då kan du rekne tida ut frå `sekund` (sekund sidan start), som i del 3.
- I Pandas: `pd.to_datetime(df["tid_utc"]).dt.tz_convert("Europe/Oslo")` gir norsk tid.
- Medan Arduinoen prøver å kome på nettet, kan det ta nokre minutt før neste måling. Då blir det hol i dataa på SD-kortet.

Feilsøking: sjå [del 3](../3-logging-til-csv/) for problem med SD-kortet og [del 4](../4-mobilnett-og-thingspeak/#feilsøking) for problem med mobilnettet og ThingSpeak.

---

**Førre del:** [Del 4: Send målingar over mobilnettet til ThingSpeak](../4-mobilnett-og-thingspeak/)
