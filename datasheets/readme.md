# Datasheets van de linefollower

| Onderdeel | Linktekst | Wat is belangrijk voor dit project? |
|---|---|---|
| Arduino Nano ESP32 | [Borddatasheet en pinout (PDF)](ABX00083-datasheet.pdf) | A0–A7 lezen de sensorbalk uit. D2–D5 sturen de H-brug aan. De sensoren gebruiken 3,3 V. |
| DRV8833-module (MJKDZ) | [Pinout van het printje en aansluitingen op de Nano](DRV8833-module-pinout.md) | Beide pinrijen staan in fysieke volgorde. EEP regelt de slaapstand, J2 houdt de module ingeschakeld en ULT meldt een fout. |
| DRV8833-chip | [Texas Instruments – elektrische specificaties (PDF)](drv8833.pdf) | Voedingsbereik van 2,7–10,8 V. De waarheidstabel toont hoe de ingangen draairichting, uitlopen en remmen bepalen. |
| Aslong JGA12-N20-50 | [Motorcatalogus – zoek op JGA12-N20-50 (PDF)](catalog%20aslong%20motor_PDF00.pdf) | Gebruik de rij voor de 6 V-uitvoering met overbrenging 50:1 en een onbelast toerental van 300 rpm. |
| Pololu QTR-8A | [Handleiding en aansluitingen sensorbalk (PDF)](QTR-8x.pdf) | Acht analoge uitgangen. De handleiding toont Vcc, GND, LEDON en de 3.3V BYPASS voor voeding vanuit de Nano. |
| XTAR 18650, 3500 mAh | [Datasheet van de beveiligde cel (PDF)](XTAR%2018650%203500.pdf) | Eén volledig geladen cel levert 4,2 V. Twee cellen in serie leveren samen 8,4 V. |
| XTAR MC1 | [Gebruiksaanwijzing van de lader (PDF)](xtar_mc1_manual.pdf) | Laad één cel per keer en let op de polariteit. De led brandt rood tijdens het laden en wordt groen zodra de cel geladen is. |
