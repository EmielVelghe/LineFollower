"""Genereer schema.svg met Python 3: python schema.py"""
from pathlib import Path
from xml.sax.saxutils import escape

parts = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 540" role="img" aria-labelledby="titel"><title id="titel">Start-stopknop op D6 met DRV8833 en twee motoren</title>',
         '<rect width="1000" height="540" fill="white"/>',
         '<g font-family="Arial, sans-serif" fill="#172c35">']

def text(x, y, label, size=16, anchor="start"):
    parts.append(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}">{escape(label)}</text>')

def wire(points):
    parts.append(f'<polyline points="{points}" stroke="#245853" stroke-width="2.5" fill="none"/>')

def circle(x, y, radius):
    parts.append(f'<circle cx="{x}" cy="{y}" r="{radius}" fill="white" stroke="#245853" stroke-width="2.5"/>')

def module(x, name):
    parts.append(f'<rect x="{x}" y="120" width="165" height="260" rx="4" fill="#f1f6f5" stroke="#245853" stroke-width="2"/>')
    text(x+82, 152, name, 17, "middle")

text(35, 48, "Start-stopknop en motoraansturing", 30)
text(35, 78, "Arduino Nano ESP32  /  DRV8833  /  twee 6 V-gelijkstroommotoren")
module(265, "Nano ESP32")
module(575, "DRV8833")
for y,left,right in [(185,"VIN","VCC"),(215,"GND","GND"),(255,"D2","IN1"),(286,"D3","IN2"),(317,"D4","IN3"),(348,"D5","IN4")]:
    text(420, y+5, left, 16, "end")
    text(585, y+5, right)
    wire(f"430,{y} 575,{y}")
text(447, 178, "+BAT")
text(447, 208, "0 V")
# Knop in rust met open contact. Beide aansluitingen eindigen op de Nano.
text(276, 260, "D6"); text(276, 330, "GND")
wire("265,255 132,255 132,269"); circle(132,273,4)
wire("132,325 265,325"); wire("132,325 132,304")
circle(132,300,4); wire("132,296 150,275")
text(35, 237, "S1 · drukknop")
text(35, 354, "Normaal open (NO)")
for y, first, name in [(230,1,"M1 · links"),(325,3,"M2 · rechts")]:
    for offset, pin in [(-20,first),(20,first+1)]:
        text(728, y+offset+5, f"OUT{pin}", 16, "end")
        wire(f"740,{y+offset} 853,{y+offset}")
    circle(853,y,20); text(853,y+6,"M",18,"middle"); text(888,y+5,name)
text(35, 421, "Voeding", 21)
text(35, 450, "+BAT = vrije plus van twee 18650-cellen in serie. Verbind met VIN en VCC.")
text(35, 477, "0 V = vrije min van het pakket. Verbind met GND van de Nano en de DRV8833.")
text(35, 508, "Bij gesloten J2 blijft EEP vrij. ULT blijft vrij. D6 gebruikt de interne pull-up.")
parts.append("</g></svg>")
Path(__file__).with_name("schema.svg").write_text("\n".join(parts)+"\n", encoding="utf-8")
