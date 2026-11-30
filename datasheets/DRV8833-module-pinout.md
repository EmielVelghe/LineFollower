# DRV8833-module (MJKDZ) – pinout

Houd de print met de opschriften naar je toe, met IN4 linksboven en EEP rechtsboven. Elke rij hieronder komt overeen met twee tegenoverliggende contacten. De soldeerbrug J2 zit bovenaan tussen beide pinrijen.

| Linkerpin | Aansluiting op de linefollower | Rechterpin | Aansluiting op de linefollower |
|---|---|---|---|
| IN4 | Nano D5 | EEP | Slaapstand-ingang, vrij bij gesloten J2 |
| IN3 | Nano D4 | OUT1 | Linkermotor, draad 1 |
| GND | Batterijmin en GND van de Nano | OUT2 | Linkermotor, draad 2 |
| VCC | Plus van het batterijpakket | OUT3 | Rechtermotor, draad 1 |
| IN2 | Nano D3 | OUT4 | Rechtermotor, draad 2 |
| IN1 | Nano D2 | ULT | Foutuitgang, vrij in dit project |

**EEP en J2.** Een laag niveau op EEP zet de driver in slaapstand. Met J2 gesloten blijft de driver ingeschakeld en kan EEP vrij blijven.

**ULT.** Deze open-drainuitgang wordt laag bij een fout. De sketch leest ULT niet uit.

**Motorsturing.** IN1 en IN2 sturen OUT1 en OUT2 aan. IN3 en IN4 sturen OUT3 en OUT4 aan. Bij vooruitrijden geeft de Nano PWM op D3 voor links en op D4 voor rechts.

[Modulefiche met pinfuncties en J2](https://robot-r-us.com.sg/p/drv8833-2channel-dc-motor-driver-module-board-1-5a-3v-10v) · [Datasheet van de chip (PDF)](drv8833.pdf)
