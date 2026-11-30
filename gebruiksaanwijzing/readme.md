# Gebruiksaanwijzing

### Opladen / vervangen van de batterijen

1. Tik op **Stop**. Koppel de USB-kabel en het batterijpakket los en neem beide 18650-cellen uit hun houders.
2. Sluit de XTAR MC1 via USB aan. Plaats één cel in de lader volgens de plus- en minmarkering.
3. Tijdens het laden brandt de led rood. Zodra de led met de cel in de lader van rood naar groen gaat, is de cel opgeladen. Herhaal dit voor de tweede cel.
4. Plaats beide opgeladen cellen volgens de markeringen terug in de houders. Gebruik bij vervanging twee bij elkaar passende, volledig opgeladen, beveiligde 18650-cellen van hetzelfde type.
5. Sluit het batterijpakket aan. De robot staat stil tot je op **Start** tikt.

[Handleiding XTAR MC1 (PDF)](https://644980.myshoptet.com/user/documents/files/xtar_mc1_manual.pdf)

### Draadloze communicatie

#### Verbinding maken

1. Schakel de robot in en open de wifi-instellingen op je smartphone of laptop.
2. Verbind met **LineFollower**. Het wachtwoord is **Rijden2026**.
3. Kies *verbonden blijven* als je toestel meldt dat het netwerk geen internet heeft.
4. Open **http://192.168.4.1** in je browser. Bovenaan zie je de robotstatus, de acht sensorwaarden en de knoppen **Start** en **Stop**.
5. Houd de pagina open en het scherm actief tijdens de rit. De robot stopt als de verbinding wegvalt of als de pagina langer dan 2,5 seconden geen status opvraagt.

#### Commando’s

Voer de opdrachten uit via de knoppen en velden op de webpagina.

| Opdracht uit het sjabloon | Bediening in LineFollower V5 |
|---|---|
| `debug [on/off]` | De status en sensorwaarden S1–S8 verschijnen automatisch. Er is geen aparte debugschakelaar. |
| `start` | Zet de gekalibreerde robot boven de lijn en tik op **Start**. |
| `stop` | Tik op **Stop** om beide motoren stil te zetten. |
| `set cycle [µs]` | Vul **Regelperiode (ms)** in, van 2 tot 100 ms. Voor 2.000 µs vul je **2** in. |
| `set power` | Vul **Snelheid (PWM)** in, van **1 tot 180**. Gebruik **Stop** om stil te staan. |
| `set diff` | Stel **Diff** in van **0 tot 1**. Bij 0 vertraagt vooral het binnenwiel. Bij 0,5 wordt de stuurcorrectie gelijk verdeeld zolang de PWM-grens dat toelaat. |
| `set kp` | Stel **Kp** in van **0 tot 150**. Dit bepaalt hoe sterk de robot reageert op de huidige afwijking van de lijn. |
| `set ki` | Stel **Ki** in van **0 tot 80**. Dit corrigeert een afwijking die aanhoudt. |
| `set kd` | Stel **Kd** in van **0 tot 10**. Dit bepaalt hoe sterk de robot reageert op veranderingen in de afwijking. |
| `calibrate black` | Houd alle acht sensoren boven zwart en tik op **Meet zwart**. |
| `calibrate white` | Houd alle acht sensoren boven wit en tik op **Meet wit**. |

Tik na het wijzigen van de regeling op **Stop en sla op**. De robot stopt en bewaart de instellingen. Tik op **Start** om opnieuw te rijden.

### Kalibratie

1. Zet de robot stil. Houd alle acht sensoren op normale rijhoogte boven de witte ondergrond van het parcours. Tik op **Meet wit**.
2. Leg op dezelfde hoogte een breed vlak van de zwarte lijntape onder alle acht sensoren. Tik op **Meet zwart** en controleer of **Gekalibreerd** verschijnt.
3. Schuif de zwarte lijn onder de uiterst linkse sensor, gezien in de rijrichting. Daalt **S1** richting 0, kies dan **Links** bij **S1 in de rijrichting**. Daalt **S8**, kies dan **Rechts**. Tik op **Stop en sla op**.
4. Schuif de lijn langzaam onder elke sensor. De waarde hoort boven zwart richting **0** te gaan en boven wit richting **1000**.
5. Zet de robot met de lijn tussen **S4 en S5** en tik op **Start**.

### Settings

| Parameter | Beginwaarde bij eerste gebruik | Laatst opgegeven proefinstelling |
|---|---:|---:|
| Kp | 28 | 150 |
| Ki | 0 | 0,2 |
| Kd | 0,35 | 3 |
| Snelheid (PWM) | 95 | 180 |
| Diff | 0 | 1 |
| Regelperiode | 10 ms | 2 ms |

De stabiliteit van de proefinstelling is nog niet bevestigd. Rijd drie volledige ronden, inclusief de kruising. Noteer de gebruikte waarden als stabiele instellingen als de robot alle drie de ronden zelfstandig aflegt.

### Start/stopbutton

**Bediening tijdens het lijnvolgen:** bij `LineFollower_V5.ino` staan **Start** en **Stop** bovenaan de webpagina, onder de sensorwaarden. Bij het inschakelen staat de robot stil. Tik op **Start** om de lijn te volgen en op **Stop** om de rit te beëindigen.

**Fysieke drukknop:** de aparte sketch `StartStopInterrupt.ino` gebruikt een normaal open drukknop tussen **D6** en **GND**. Zet voor deze proef de wielen vrij van de grond. Druk één keer om beide motoren vooruit te laten draaien. Laat de knop los en druk opnieuw om te stoppen. De seriële monitor toont bij **115200 baud** de melding **START** of **STOP**. Upload na de proef opnieuw `LineFollower_V5.ino` om het parcours te rijden.
