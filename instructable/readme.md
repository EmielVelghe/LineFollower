# Instructable

Een instructable is een stappenplan - zonder verdere uitleg - hoe je vertrekkend van de bill of materials en gebruik makend van de technische tekeningen de robot kan nabouwen. Ook de nodige stappen om de microcontroller te compileren en te uploaden staan beschreven.  

### Stap 1 – Bestel de componenten

Bestel de nieuwe onderdelen uit de [bill of materials](https://github.com/EmielVelghe/LineFollower/blob/main/bill%20of%20materials/readme.md) en verzamel de recuperatieonderdelen. Kies de analoge Pololu QTR-8A en controleer vóór bestelling of de batterijhouders geschikt zijn voor de lengte van de beveiligde XTAR-cellen. Leg ook een USB-C-datakabel en een multimeter klaar.

### Stap 2 – Monteer de robot

Monteer de twee N20-motoren volgens de mechanische tekening en bevestig de wielen op de assen. Plaats de sensorbalk voor de wielen, dwars op de rijrichting, met de sensoren naar beneden en ongeveer 3 mm boven het parcours. Bevestig de batterijhouders en de experimenteerprint. Controleer of beide wielen vrij draaien.

### Stap 3 – Sluit de sensorbalk aan

Verwijder de batterijen en koppel USB los. Volg het [volledige elektrische schema](https://chatgpt.com/library?file_id=libfile_6459ced9d3708191b989a943c3a44499&account_id=personal).

| QTR-8A | Arduino Nano ESP32 |
|---|---|
| Vcc | 3V3 |
| GND | GND |
| Uitgangen 1, 2, 3, 4 | Respectievelijk A0, A1, A2, A3 |
| Uitgangen 5, 6, 7, 8 | Respectievelijk A4, A5, A6, A7 |

Verbind bij deze 3,3 V-voeding de twee pads met het opschrift **3.3V BYPASS** met elkaar. Laat **LEDON** vrij.

### Stap 4 – Sluit de H-brug en de motoren aan

| DRV8833 | Aansluiting |
|---|---|
| IN1, IN2 | Nano D2, D3 |
| IN3, IN4 | Nano D4, D5 |
| OUT1, OUT2 | Twee draden van de linkermotor |
| OUT3, OUT4 | Twee draden van de rechtermotor |

Laat ULT vrij. Controleer op de gebruikte module of soldeerbrug J2 gesloten is en laat EEP dan vrij. Gebruik voor start en stop de telefoonbediening van V5.

### Stap 5 – Sluit de batterijhouders in serie aan

Verbind de plus van de eerste lege houder met de min van de tweede. Verbind de vrije min met GND van de Nano en GND van de H-brug. Meet vóór het aansluiten van de pakketplus de polariteit en spanning met de multimeter op gelijkspanning. Twee volle cellen leveren samen circa 8,4 V. Haal de cellen weer uit de houders. Verbind de vrije plus met VIN van de Nano en VCC van de H-brug. Laat VBUS vrij.

### Stap 6 – Compileer en upload de sketch

1. Installeer Arduino IDE en installeer via **Boards Manager** het pakket **Arduino ESP32 Boards**.
2. Download [LineFollower_V5.ino](https://chatgpt.com/library?file_id=libfile_3a9573d5c720819198422c53cf4ee806&account_id=personal) en open het bestand in Arduino IDE. Sta toe dat de IDE de sketch in een gelijknamige map plaatst.
3. Sluit de Nano zonder batterijen via de USB-C-datakabel aan op de computer.
4. Selecteer **Arduino Nano ESP32** en de USB-poort van het bord.
5. Klik op **Verifiëren** om te compileren. Klik na een geslaagde compilatie op **Uploaden**. Wacht op de uploadbevestiging en koppel USB los.

### Stap 7 – Verbind de telefoon

Zet de robot met de wielen vrij van de grond en plaats de batterijen. Verbind de telefoon met wifi **LineFollower**, wachtwoord **Rijden2026**. Kies indien gevraagd om verbonden te blijven zonder internet. Open **http://192.168.4.1** in de browser.

### Stap 8 – Kalibreer en stel de sensorvolgorde in

1. Houd alle acht sensoren op rijhoogte boven de witte ondergrond en tik op **Meet wit**.
2. Houd alle acht op dezelfde hoogte boven een breed vlak van dezelfde zwarte tape als het parcours en tik op **Meet zwart**. Wacht op **Gekalibreerd**.
3. Leg de zwarte lijn onder de uiterst linkse sensor, gezien in de rijrichting. Kies bij **S1 in de rijrichting** voor **Links** als S1 richting 0 gaat, of voor **Rechts** als S8 richting 0 gaat.
4. Stel voor de eerste proefrit Kp in op **28**, Ki op **0**, Kd op **0,35**, snelheid op **95**, Diff op **0** en regelperiode op **10 ms**. Tik op **Stop en sla op**.

### Stap 9 – Test de rijrichting en het parcours

Houd de wielen vrij en plaats een zwarte strook onder S4 en S5. Tik kort op **Start**, controleer of beide wielen vooruit draaien en tik op **Stop**. Zet de robot op het parcours met de lijn tussen S4 en S5. Tik opnieuw op **Start** en houd de bedieningspagina open. Controleer of de robot de lijn volgt en op de kruising rechtdoor rijdt. Tik na de proefrit op **Stop**.
