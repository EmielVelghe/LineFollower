// Arduino Nano ESP32. Installeer SerialCommands (Pedro Pereira) via Library Manager.
// Monitor: 115200 baud, regeleinde Newline. Knop: normaal open tussen D6 en GND.
// Commando's: start, stop, status, debug on, debug off, set cycle 500000.
// Wifi: LineFollower-Basis / Rijden2026. De Arduino toont het IP-adres via USB.
// Start/stop bedient de ingebouwde led; de motoruitgangen D2-D5 blijven laag.
#include <Arduino.h>
#include <SerialCommands.h>
#include <WiFi.h>
#include <WebServer.h>
#include <EEPROM.h>

const uint32_t kenmerk = 0x4C464231;
const uint32_t minUs = 1000, maxUs = 2000000;
struct Instellingen {
  uint32_t versie, cyclusUs, debugAan;
};
Instellingen config = {kenmerk, 500000, 0};
EEPROMClass opslag("lfbasis");
bool opslagKlaar = false, actief = false, ledAan = false;
uint32_t vorigeCyclus = 0, laatsteDebug = 0;
WebServer web(80);
char buffer[64];
SerialCommands terminal(&Serial, buffer, sizeof(buffer), "\n", " ");

portMUX_TYPE slot = portMUX_INITIALIZER_UNLOCKED;
volatile bool flank = false;
bool controleerKnop = true, losgelaten = false;
uint32_t laatsteFlank = 0;

void ARDUINO_ISR_ATTR knopInterrupt() {
  portENTER_CRITICAL_ISR(&slot);
  flank = true;
  portEXIT_CRITICAL_ISR(&slot);
}

void zetActief(bool aan) {
  actief = aan;
  ledAan = aan;
  vorigeCyclus = micros();
  digitalWrite(LED_BUILTIN, ledAan ? HIGH : LOW);
}

void leesKnop() {
  portENTER_CRITICAL(&slot);
  bool gewijzigd = flank;
  flank = false;
  portEXIT_CRITICAL(&slot);
  uint32_t nu = millis();
  if (gewijzigd) {
    controleerKnop = true;
    laatsteFlank = nu;
  }
  if (!controleerKnop || nu - laatsteFlank < 35) return;
  controleerKnop = false;
  if (digitalRead(D6) == HIGH) losgelaten = true;
  else if (losgelaten) {
    losgelaten = false;
    zetActief(!actief);
  }
}

String toestand() {
  String s = actief ? "START" : "STOP";
  s += " | cyclus (us): ";
  s += config.cyclusUs;
  s += config.debugAan ? " | debug on" : " | debug off";
  return s;
}

bool pasAan(unsigned long cyclus, bool debug) {
  if (cyclus == config.cyclusUs && debug == config.debugAan && opslagKlaar) return true;
  Instellingen nieuw = {kenmerk, (uint32_t)cyclus, (uint32_t)debug};
  if (!opslagKlaar) return false;
  opslag.put(0, nieuw);
  if (!opslag.commit()) {
    opslag.put(0, config);
    return false;
  }
  config = nieuw;
  vorigeCyclus = micros();
  return true;
}

String opdracht(String cmd) {
  cmd.trim();
  if (cmd == "start" || cmd == "stop") {
    zetActief(cmd == "start");
  } else if (cmd == "debug on" || cmd == "debug off") {
    if (!pasAan(config.cyclusUs, cmd == "debug on")) return "Fout: opslaan mislukt";
  } else if (cmd.startsWith("set cycle ")) {
    String getal = cmd.substring(10);
    if (!getal.length() || getal.length() > 7) return "Fout: gebruik 1000..2000000 us";
    for (unsigned i = 0; i < getal.length(); i++)
      if (getal[i] < '0' || getal[i] > '9') return "Fout: gebruik een geheel getal";
    unsigned long us = getal.toInt();
    if (us < minUs || us > maxUs) return "Fout: gebruik 1000..2000000 us";
    if (!pasAan(us, config.debugAan)) return "Fout: opslaan mislukt";
  } else if (cmd != "status") {
    return "Fout: start | stop | status | debug on/off | set cycle 500000";
  }
  return toestand();
}

void serieel(SerialCommands* bron, const char* naam) {
  String regel = naam;
  while (char* woord = bron->Next()) { regel += ' '; regel += woord; }
  Serial.println(opdracht(regel));
}
void doeStart(SerialCommands* b) { serieel(b,"start"); }
void doeStop(SerialCommands* b) { serieel(b,"stop"); }
void doeStatus(SerialCommands* b) { serieel(b,"status"); }
void doeSet(SerialCommands* b) { serieel(b,"set"); }
void doeDebug(SerialCommands* b) { serieel(b,"debug"); }
void onbekend(SerialCommands*, const char*) { Serial.println("Gebruik start, stop, status, debug on/off of set cycle 500000"); }
SerialCommand startCmd("start",doeStart), stopCmd("stop",doeStop), statusCmd("status",doeStatus);
SerialCommand setCmd("set",doeSet), debugCmd("debug",doeDebug);

const char pagina[] PROGMEM = R"HTML(<!doctype html><html lang="nl"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>LineFollower basis</title>
<style>body{font:18px system-ui;max-width:32rem;margin:2rem auto;padding:0 1rem}button,input{font:inherit;padding:.5rem;margin:.2rem}</style>
<h1>LineFollower basis</h1><p id="status">Verbinden…</p>
<button onclick="stuur('start')">Start</button><button onclick="stuur('stop')">Stop</button>
<p><label>Cyclus (µs) <input type="number" id="us" min="1000" max="2000000" placeholder="500000"></label>
<button onclick="stuur('set cycle '+document.getElementById('us').value)">Opslaan</button></p>
<button onclick="stuur('debug on')">Debug aan</button><button onclick="stuur('debug off')">Debug uit</button>
<p id="antwoord" role="status"></p>
<script>
async function stuur(cmd){const a=document.querySelector('#antwoord');try{
 const r=await fetch('/opdracht',{method:'POST',body:new URLSearchParams({cmd})});a.textContent=await r.text();
}catch{a.textContent='Geen verbinding';}}
async function ververs(){const s=document.querySelector('#status');try{
 const r=await fetch('/status',{cache:'no-store'});s.textContent=await r.text();
}catch{s.textContent='Geen verbinding';}setTimeout(ververs,600);}ververs();
</script></html>)HTML";

void setup() {
  Serial.begin(115200);
  for (int pin : {D2,D3,D4,D5}) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
  pinMode(LED_BUILTIN, OUTPUT);
  zetActief(false);
  pinMode(D6, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(D6), knopInterrupt, CHANGE);
  laatsteFlank = millis();

  opslagKlaar = opslag.begin(sizeof(config));
  if (opslagKlaar) {
    Instellingen oud;
    opslag.get(0, oud);
    if (oud.versie == kenmerk && oud.cyclusUs >= minUs && oud.cyclusUs <= maxUs && oud.debugAan <= 1) config = oud;
  }
  terminal.AddCommand(&startCmd); terminal.AddCommand(&stopCmd); terminal.AddCommand(&statusCmd);
  terminal.AddCommand(&setCmd); terminal.AddCommand(&debugCmd); terminal.SetDefaultHandler(onbekend);
  WiFi.mode(WIFI_AP);
  if (WiFi.softAP("LineFollower-Basis","Rijden2026")) {
    Serial.println(WiFi.softAPIP());
    web.on("/",HTTP_GET,[](){web.send_P(200,"text/html; charset=utf-8",pagina);});
    web.on("/status",HTTP_GET,[](){web.send(200,"text/plain",toestand());});
    web.on("/opdracht",HTTP_POST,[](){
      String antwoord = opdracht(web.arg("cmd"));
      web.send(antwoord.startsWith("Fout") ? 400 : 200,"text/plain",antwoord);
    });
    web.begin();
  } else Serial.println("Wifi starten mislukt");
}

void loop() {
  terminal.ReadSerial();
  web.handleClient();
  leesKnop();
  uint32_t nu = micros();
  uint32_t verlopen = nu - vorigeCyclus;
  if (actief && verlopen >= config.cyclusUs) {
    uint32_t stappen = verlopen / config.cyclusUs;
    vorigeCyclus += stappen * config.cyclusUs;
    if (stappen % 2) ledAan = !ledAan;
    digitalWrite(LED_BUILTIN, ledAan ? HIGH : LOW);
  }
  if (config.debugAan && millis() - laatsteDebug >= 1000) {
    laatsteDebug = millis();
    Serial.println(toestand());
  }
}
