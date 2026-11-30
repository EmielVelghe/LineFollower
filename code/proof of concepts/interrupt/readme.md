# Start-stop-interrupt – proof of concept

Met één druk op een normaal open knop starten beide motoren. De volgende druk stopt ze. De Nano detecteert de flanken op D6 met een hardware-interrupt (`CHANGE`). Na 35 ms stabiel contact verwerkt de sketch de knopdruk. Eerst loslaten is nodig om opnieuw te schakelen.

## Schema en bestanden

![Aansluitschema van de drukknop op D6, de Nano, de DRV8833 en beide motoren](schema.svg)

[Schema op volledige grootte](schema.svg) · [Bewerkbare bron van het schema](schema.py) · [Arduino-sketch](StartStopInterrupt.ino)

Voer na het aanpassen van de bron `python schema.py` uit om de SVG opnieuw te genereren.

## Benodigdheden

Arduino Nano ESP32, USB-C-datakabel, normaal open drukknop, DRV8833-module, twee 6 V-motoren, twee beschermde 18650-cellen met geschikte houders en aansluitdraden.

## Aansluitingen

| Van | Naar | Functie |
|---|---|---|
| Drukknop, contact 1 | Nano D6 | Interrupt-ingang met interne pull-up |
| Drukknop, contact 2 | Nano GND | Indrukken trekt D6 laag |
| Nano D2 | DRV8833 IN1 | Linkermotor, laag tijdens vooruitrijden |
| Nano D3 | DRV8833 IN2 | Linkermotor, PWM 120/255 bij START |
| Nano D4 | DRV8833 IN3 | Rechtermotor, PWM 120/255 bij START |
| Nano D5 | DRV8833 IN4 | Rechtermotor, laag tijdens vooruitrijden |
| DRV8833 OUT1 en OUT2 | Twee draden van de linkermotor | Eén draad per uitgang |
| DRV8833 OUT3 en OUT4 | Twee draden van de rechtermotor | Eén draad per uitgang |
| Plus van houder 1 | Min van houder 2 | Serieschakeling |
| Vrije pakketplus | Nano VIN en DRV8833 VCC | Voeding, circa 8,4 V bij volle cellen |
| Vrije pakketmin | Nano GND en DRV8833 GND | Gemeenschappelijke massa |

Bij de gebruikte module blijft **EEP** vrij als soldeerbrug **J2** gesloten is. **ULT** blijft vrij. Zie ook de [modulepinout](../../../datasheets/DRV8833-module-pinout.md).

## Nabouwen en testen

1. Haal de cellen uit de houders en koppel USB los. Sluit de drukknop, de H-brug en de motoren aan volgens de tabel. Gebruik bij een vierpotige drukknop twee contacten die alleen bij indrukken met elkaar verbonden zijn. Controleer dit zo nodig met een multimeter.
2. Controleer polariteit en pakketspanning voordat je de pakketplus aansluit. Laat de motorvoeding losgekoppeld voor het uploaden.
3. Open [StartStopInterrupt.ino](StartStopInterrupt.ino) in Arduino IDE. Laat de IDE zo nodig een gelijknamige sketchmap aanmaken. Selecteer **Arduino Nano ESP32** en de USB-poort. Klik op **Verifiëren** en vervolgens op **Uploaden**.
4. Test de knop eerst via USB. Open de seriële monitor op **115200 baud** en druk op RESET met de knop los. Je hoort **STOP** te zien. Druk de knop in en houd hem een seconde vast: **START** verschijnt één keer. Laat los en druk opnieuw: **STOP** verschijnt één keer.
5. Koppel USB los, zet beide wielen vrij van de grond en sluit de batterijvoeding aan. Na inschakelen staan beide wielen stil. Druk eenmaal: beide wielen moeten vooruit draaien. Laat los: ze blijven draaien. Druk opnieuw: beide motoren stoppen.
6. Herhaal de proef drie keer. De proef slaagt wanneer elke druk precies één omschakeling geeft en beide motoren telkens samen starten en stoppen.
