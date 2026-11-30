// Proof of concept voor LineFollower: smartphone <-> Arduino Nano ESP32.
#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);
const int motorPinnen[] = {D2, D3, D4, D5};
const int maxPwm = 180;
int ingesteldePwm = 95;
unsigned long ontvangen = 0;

const char pagina[] PROGMEM = R"HTML(<!doctype html>
<html lang="nl"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>LineFollower | Wifi-test</title>
<style>body{font:18px system-ui;margin:2rem auto;padding:0 1rem;max-width:28rem}input,button{font:inherit;padding:.45rem}output{display:block;margin:1rem 0}</style>
<h1>LineFollower wifi-test</h1>
<form id="formulier"><label>Gewenste PWM (0–180) <input name="pwm" type="number" min="0" max="180" required value="95"></label>
<button>Verstuur</button></form>
<output id="antwoord" aria-live="polite"></output>
<h2>Status van de Nano</h2><p id="status">Verbinden…</p>
<script>
const form=document.getElementById('formulier');
form.onsubmit=async e=>{
 e.preventDefault();
 try {
   const r=await fetch('/instellen',{method:'POST',body:new URLSearchParams(new FormData(form))});
   document.getElementById('antwoord').textContent=await r.text();
 } catch { document.getElementById('antwoord').textContent='Geen antwoord ontvangen.'; }
};
async function leesStatus(){
 const veld=document.getElementById('status');
 try {
   const r=await fetch('/status',{cache:'no-store'});
   const s=await r.json();
   veld.textContent='PWM: '+s.pwm+' | Ontvangen opdrachten: '+s.aantal+' | Bedrijfstijd: '+s.seconden+' s';
 } catch { veld.textContent='Verbinding verbroken'; }
 setTimeout(leesStatus,1000);
}
leesStatus();
</script></html>)HTML";

void stuurStatus() {
  char json[112];
  snprintf(json,sizeof(json),"{\"pwm\":%d,\"aantal\":%lu,\"seconden\":%lu}",
           ingesteldePwm,ontvangen,millis()/1000UL);
  server.sendHeader("Cache-Control","no-store");
  server.send(200,"application/json",json);
}

void ontvangInstelling() {
  String tekst=server.arg("pwm");
  bool geldig=tekst.length()>=1 && tekst.length()<=3;
  for (unsigned int i=0; i<tekst.length() && geldig; i++) {
    geldig=tekst[i]>='0' && tekst[i]<='9';
  }
  long waarde=tekst.toInt();
  if (!geldig || waarde>maxPwm) {
    server.send(400,"text/plain","Geef een geheel getal van 0 tot 180.");
    return;
  }
  ingesteldePwm=waarde;
  ontvangen++;
  Serial.print("Opdracht ontvangen, PWM = ");
  Serial.println(ingesteldePwm);
  server.send(200,"text/plain",String("Nano bevestigt PWM ")+ingesteldePwm);
}

void setup() {
  for (int pin : motorPinnen) {
    pinMode(pin,OUTPUT);
    digitalWrite(pin,LOW);
  }
  Serial.begin(115200);
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP("LineFollower-Test","Rijden2026")) {
    Serial.println("Wifi starten mislukt");
    return;
  }
  Serial.print("Open http://");
  Serial.println(WiFi.softAPIP());
  server.on("/",HTTP_GET,[](){ server.send_P(200,"text/html; charset=utf-8",pagina); });
  server.on("/instellen",HTTP_POST,ontvangInstelling);
  server.on("/status",HTTP_GET,stuurStatus);
  server.begin();
}

void loop() {
  server.handleClient();
}
