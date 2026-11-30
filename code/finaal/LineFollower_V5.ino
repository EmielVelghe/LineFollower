// Nano ESP32, QTR-8A (3V3), DRV8833. Sensor 1 zit LINKS in de rijrichting.
// Sensoren 1..8: A0 A1 A2 A3 A4 A5 A6 A7 (ADC1 en ADC2).
// DRV8833 IN1 IN2 IN3 IN4: D2 D3 D4 D5.
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <math.h>
#include <stdlib.h>

// A0-A3 zijn ADC1 kanaal 0-3, A4-A7 zijn ADC2 kanaal 0-3.
#include <esp_idf_version.h>
#if ESP_IDF_VERSION_MAJOR >= 5
#include <esp_adc/adc_oneshot.h>
adc_oneshot_unit_handle_t adcEenheden[2] = {};
#else
#include <driver/adc.h>
#endif

bool adcGereed = false;

bool startADC() {
#if ESP_IDF_VERSION_MAJOR >= 5
  for (int groep=0; groep<2; groep++) {
    adc_oneshot_unit_init_cfg_t unit = {};
    unit.unit_id = groep == 0 ? ADC_UNIT_1 : ADC_UNIT_2;
    if (adc_oneshot_new_unit(&unit,&adcEenheden[groep]) != ESP_OK) return false;
    adc_oneshot_chan_cfg_t cfg = {};
    cfg.atten = ADC_ATTEN_DB_11;
    cfg.bitwidth = ADC_BITWIDTH_12;
    for (int k=0; k<4; k++)
      if (adc_oneshot_config_channel(adcEenheden[groep],(adc_channel_t)k,&cfg) != ESP_OK) return false;
  }
#else
  if (adc1_config_width(ADC_WIDTH_BIT_12) != ESP_OK) return false;
  for (int k=0; k<4; k++) {
    if (adc1_config_channel_atten((adc1_channel_t)k,ADC_ATTEN_DB_11) != ESP_OK ||
        adc2_config_channel_atten((adc2_channel_t)k,ADC_ATTEN_DB_11) != ESP_OK) return false;
  }
#endif
  return true;
}

bool leesSensor(int index,int& waarde) {
  if (!adcGereed) return false;
  for (int poging=0; poging<3; poging++) {
#if ESP_IDF_VERSION_MAJOR >= 5
    esp_err_t resultaat = adc_oneshot_read(adcEenheden[index/4],(adc_channel_t)(index%4),&waarde);
#else
    if (index<4) {
      waarde=adc1_get_raw((adc1_channel_t)index);
      return waarde>=0 && waarde<=4095;
    }
    esp_err_t resultaat=adc2_get_raw((adc2_channel_t)(index-4),ADC_WIDTH_BIT_12,&waarde);
#endif
    if (resultaat==ESP_OK) return waarde>=0 && waarde<=4095;
    if (resultaat!=ESP_ERR_TIMEOUT) return false;
    delayMicroseconds(100);
  }
  return false;
}
const bool keerLinksOm = true, keerRechtsOm = false;
const int maxPWM = 180;
const int zwartDrempel = 550;
const unsigned long maxKruisingTijd = 700;
unsigned long regelTijd = 10; // milliseconden
float diff = 0.0f; // 0: binnenwiel vertragen, 0.5: correctie gelijk verdelen
bool s1Rechts = false;
const char* netwerk = "LineFollower";
const char* wachtwoord = "Rijden2026";

struct Kalibratie { int zwart[8], wit[8]; };
Kalibratie actief, nieuw;
bool meetZwart = false, meetWit = false, klaar = false;
bool rijdt = false, kruising = false, vorigeGeldig = false;
float kp = 28, ki = 0, kd = 0.35, integraal = 0, vorigeFout = 0, afgeleide = 0;
int snelheid = 95, lijn[8];
unsigned long vorigeStap = 0, kruisingStart = 0, laatsteContact = 0;
char diagnose[96];
const char* status = "Kalibreer eerst";
Preferences geheugen;
WebServer server(80);

void motor(int in1, int in2, bool omkeren, int pwm) {
  pwm = constrain(pwm, -maxPWM, maxPWM);
  omkeren = omkeren != (pwm < 0);
  pwm = abs(pwm);
  analogWrite(omkeren ? in1 : in2, 0);
  analogWrite(omkeren ? in2 : in1, pwm);
}
void rijd(int links, int rechts) {
  motor(D2,D3,keerLinksOm,links);
  motor(D4,D5,keerRechtsOm,rechts);
}
void resetPID() {
  integraal = 0;
  afgeleide = 0;
  vorigeGeldig = false;
}
void stop(const char* reden) {
  rijd(0,0);
  rijdt = false;
  kruising = false;
  resetPID();
  status = reden;
}
bool geldig(const Kalibratie& k);
bool geldig(const Kalibratie& k) {
  for (int i=0; i<8; i++) {
    if (k.zwart[i]<0 || k.zwart[i]>4095 || k.wit[i]<0 || k.wit[i]>4095 ||
        abs(k.zwart[i]-k.wit[i])<100) return false;
  }
  return true;
}
void bericht(int code, const char* tekst) { server.send(code,"text/plain; charset=utf-8",tekst); }

void kalibreer(bool zwart) {
  stop("Kalibratie bezig");
  int* ref = zwart ? nieuw.zwart : nieuw.wit;
  long som[8] = {};
  for (int n=0; n<24; n++) {
    for (int i=0; i<8; i++) {
      int raw;
      if (!leesSensor(i,raw)) {
        status="Sensorlezing mislukt. Herhaal de meting.";
        bericht(503,status); return;
      }
      som[i]+=raw;
    }
    delay(2);
  }
  for (int i=0; i<8; i++) ref[i] = som[i]/24;
  if (zwart) meetZwart=true; else meetWit=true;
  if (!meetZwart || !meetWit) {
    status = zwart ? "Zwart gemeten. Meet nu wit." : "Wit gemeten. Meet nu zwart.";
  } else if (!geldig(nieuw)) {
    for (int i=0; i<8; i++) {
      if (abs(nieuw.zwart[i]-nieuw.wit[i])<100) {
        snprintf(diagnose,sizeof(diagnose),"Sensor %d (A%d): te weinig verschil. Meet wit en zwart opnieuw.",i+1,i);
        break;
      }
    }
    status = diagnose;
    meetWit=meetZwart=false;
    klaar=false;
  } else {
    actief=nieuw;
    klaar=true;
    meetWit=meetZwart=false;
    status = geheugen.putBytes("referenties",&actief,sizeof(actief)) == sizeof(actief)
             ? "Gekalibreerd" : "Gekalibreerd voor deze sessie";
  }
  bericht(200,status);
}
// De middelste van drie metingen onderdrukt een losse uitschieter.
int mediaan(int a, int b, int c) {
  return max(min(a,b),min(max(a,b),c));
}

int zwartSterkte(int raw, bool gekalibreerd, int wit, int zwart) {
  long waarde = gekalibreerd ? map(raw,wit,zwart,0,1000) : map(raw,0,4095,0,1000);
  return constrain(waarde,0L,1000L);
}

bool leesLijn() {
  int meting[8];
  for (int i=0; i<8; i++) {
    int a,b,c;
    if (!leesSensor(i,a) || !leesSensor(i,b) || !leesSensor(i,c)) return false;
    int raw=mediaan(a,b,c);
    // Voor de regeling: wit = 0 en zwart = 1000, ook bij omgekeerde polariteit.
    meting[i] = zwartSterkte(raw,klaar,actief.wit[i],actief.zwart[i]);
  }
  memcpy(lijn,meting,sizeof(lijn));
  return true;
}
void regel(unsigned long nu, float dt) {
  int donker=0, piek=0, som=0;
  long gewogen=0;
  for (int i=0; i<8; i++) {
    if (lijn[i]>=zwartDrempel) donker++;
    piek=max(piek,lijn[i]);
    int gewicht = lijn[i] > 100 ? lijn[i] : 0;
    som+=gewicht;
    gewogen+=gewicht*(2*i-7);
  }
  if (!kruising && donker>=6) {
    kruising=true;
    kruisingStart=nu;
    resetPID();
  }
  if (kruising) {
    if (nu-kruisingStart>=maxKruisingTijd) { stop("Kruising te breed of lijn kwijt"); return; }
    if (donker>=4 || nu-kruisingStart<60) {
      status="Kruising: rechtdoor";
      rijd(snelheid,snelheid);
      return;
    }
    kruising=false;
  }
  if (piek<350) { stop("Lijn kwijt"); return; }
  float fout = gewogen/(2.0f*som);
  if (s1Rechts) fout = -fout;
  float helling = vorigeGeldig ? (fout-vorigeFout)/dt : 0;
  afgeleide += dt/(0.04f+dt)*(helling-afgeleide);
  float kandidaat = ki>0 ? constrain(integraal+fout*dt,-4.0f,4.0f) : 0;
  float stuur = kp*fout + ki*kandidaat + kd*afgeleide;
  if (fabs(stuur)<snelheid || stuur*fout<=0) integraal=kandidaat;
  vorigeFout=fout;
  vorigeGeldig=true;
  // Verdeel het gevraagde snelheidsverschil zoals in de voorbeeldcode.
  int verschil = constrain((int)lroundf(kp*fout+ki*integraal+kd*afgeleide), -2*maxPWM, 2*maxPWM);
  int buiten = min(maxPWM, snelheid + (int)lroundf(diff*abs(verschil)));
  int binnen = max(-maxPWM, buiten-abs(verschil));
  if (verschil>=0) rijd(buiten,binnen);
  else rijd(binnen,buiten);
  status="Volgt lijn";
}
bool getal(const char* naam, float laag, float hoog, float& waarde) {
  String s=server.arg(naam);
  char* eind;
  waarde=strtof(s.c_str(),&eind);
  return eind!=s.c_str() && *eind==0 && isfinite(waarde) && waarde>=laag && waarde<=hoog;
}
void instellingen() {
  float p,i,d,v,mix,ms,richting;
  if (!getal("kp",0,150,p) || !getal("ki",0,80,i) || !getal("kd",0,10,d) ||
      !getal("v",1,maxPWM,v) || !getal("diff",0,1,mix) || !getal("ms",2,100,ms) ||
      !getal("richting",0,1,richting)) { bericht(400,"Controleer alle waarden."); return; }
  stop("Instellingen aangepast");
  kp=p; ki=i; kd=d; snelheid=lroundf(v); diff=mix; regelTijd=lroundf(ms);
  s1Rechts = richting==1;
  float waarden[] = {kp,ki,kd,(float)snelheid,diff,(float)regelTijd,(float)s1Rechts};
  bool bewaard = geheugen.putBytes("regeling5",waarden,sizeof(waarden))==sizeof(waarden);
  bericht(200,bewaard ? "Opgeslagen. Druk op Start." : "Actief voor deze sessie. Druk op Start.");
}

const char pagina[] PROGMEM = R"HTML(<!doctype html><html lang="nl"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>LineFollower</title>
<style>
*{box-sizing:border-box}body{font:17px system-ui;background:#eef3f1;color:#172c28;max-width:34rem;margin:auto;padding:1rem}
section{background:white;border-radius:12px;padding:1rem;margin:1rem 0}h1,h2{margin:.2rem 0 .8rem}
button,input{font:inherit;padding:.65rem;border-radius:7px}button{border:0;background:#185842;color:white;cursor:pointer;margin:.15rem}
.stop{background:#992f36}label{display:flex;justify-content:space-between;align-items:center;margin:.4rem 0}input{width:7rem;border:1px solid #889b94}
output{display:block;margin-top:.6rem}#waarden{font:15px monospace;overflow-wrap:anywhere}
</style><h1>LineFollower V5</h1><section><strong id="status">Verbinden…</strong><p id="waarden"></p>
<button onclick="actie('start')">Start</button><button class="stop" onclick="actie('stop')">Stop</button><output id="melding"></output></section>
<section><h2>Regeling</h2><form id="regeling">
<label>Kp<input name="kp" type="number" min="0" max="150" step="any" required></label>
<label>Ki<input name="ki" type="number" min="0" max="80" step="any" required></label>
<label>Kd<input name="kd" type="number" min="0" max="10" step="any" required></label>
<label>Snelheid (PWM)<input name="v" type="number" min="1" max="180" required></label>
<label>Diff (0 tot 1)<input name="diff" type="number" min="0" max="1" step="0.01" required></label>
<label>Regelperiode (ms)<input name="ms" type="number" min="2" max="100" required></label>
<label>S1 in de rijrichting<select name="richting"><option value="0">Links</option><option value="1">Rechts</option></select></label>
<button>Stop en sla op</button></form></section>
<section><h2>Kalibratie</h2><p>Houd alle acht sensoren op rijhoogte boven de gekozen kleur.</p>
<button onclick="actie('wit')">Meet wit</button><button onclick="actie('zwart')">Meet zwart</button></section>
<script>
const form=document.querySelector('form'), msg=document.querySelector('#melding');
let ingevuld=false;
async function actie(p,data){
 try{const r=await fetch('/'+p,{method:'POST',body:data});msg.textContent=await r.text();}
 catch{msg.textContent='Geen verbinding';}
}
form.onsubmit=e=>{e.preventDefault();actie('instellen',new URLSearchParams(new FormData(form)))};
async function ververs(){
 try{const r=await fetch('/status',{cache:'no-store'}),s=await r.json();
 document.querySelector('#status').textContent=s.status;
 document.querySelector('#waarden').textContent=(s.klaar?'Gekalibreerd':'Ongekalibreerd')+' · zwart 0 / wit 1000 · '+s.sensoren.map((v,i)=>'S'+(i+1)+'='+v).join(' | ');
 if(!ingevuld){for(const n of ['kp','ki','kd','v','diff','ms','richting'])form.elements[n].value=s[n];ingevuld=true;}
 }catch{document.querySelector('#status').textContent='Verbinding verbroken';}
 setTimeout(ververs,400);
}ververs();
</script></html>)HTML";

void stuurStatus() {
  laatsteContact=millis();
  char json[420];
  snprintf(json,sizeof(json),
    "{\"status\":\"%s\",\"klaar\":%d,\"kp\":%.4f,\"ki\":%.4f,\"kd\":%.4f,\"v\":%d,"
    "\"diff\":%.3f,\"ms\":%lu,\"richting\":%d,\"sensoren\":[%d,%d,%d,%d,%d,%d,%d,%d]}",status,klaar,kp,ki,kd,snelheid,diff,regelTijd,(int)s1Rechts,
    1000-lijn[0],1000-lijn[1],1000-lijn[2],1000-lijn[3],
    1000-lijn[4],1000-lijn[5],1000-lijn[6],1000-lijn[7]);
  server.sendHeader("Cache-Control","no-store");
  server.send(200,"application/json",json);
}
void startRit() {
  if (!klaar || meetWit || meetZwart) { bericht(409,"Meet eerst wit en zwart."); return; }
  if (!rijdt) {
    if (!leesLijn()) { stop("Sensorlezing mislukt"); bericht(503,status); return; }
    bool opLijn=false;
    for (int waarde:lijn) if (waarde>=350) opLijn=true;
    if (!opLijn) { bericht(409,"Zet de sensorbalk boven de zwarte lijn."); return; }
    resetPID();
    rijdt=true;
    vorigeStap=laatsteContact=millis();
  }
  bericht(200,"Gestart");
}
void setup() {
  Serial.begin(115200);
  for (int pin : {D2,D3,D4,D5}) pinMode(pin,OUTPUT);
  rijd(0,0);
  adcGereed=startADC();
  geheugen.begin("lijn-a0-a7",false);
  if (geheugen.getBytesLength("referenties")==sizeof(actief) &&
      geheugen.getBytes("referenties",&actief,sizeof(actief))==sizeof(actief)) klaar=geldig(actief);
  float cfg[7];
  if (geheugen.getBytesLength("regeling5")==sizeof(cfg) &&
      geheugen.getBytes("regeling5",cfg,sizeof(cfg))==sizeof(cfg) &&
      cfg[0]>=0 && cfg[0]<=150 && cfg[1]>=0 && cfg[1]<=80 && cfg[2]>=0 && cfg[2]<=10 &&
      cfg[3]>=1 && cfg[3]<=maxPWM && cfg[4]>=0 && cfg[4]<=1 &&
      cfg[5]>=2 && cfg[5]<=100 && (cfg[6]==0 || cfg[6]==1)) {
    kp=cfg[0]; ki=cfg[1]; kd=cfg[2]; snelheid=lroundf(cfg[3]);
    diff=cfg[4]; regelTijd=lroundf(cfg[5]); s1Rechts=cfg[6]==1;
  }
  if (klaar) status="Gestopt";
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(netwerk,wachtwoord)) { Serial.println("Wifi starten mislukt"); return; }
  Serial.println(WiFi.softAPIP());
  server.on("/",HTTP_GET,[](){server.send_P(200,"text/html; charset=utf-8",pagina);});
  server.on("/status",HTTP_GET,stuurStatus);
  server.on("/start",HTTP_POST,startRit);
  server.on("/stop",HTTP_POST,[](){stop("Gestopt"); bericht(200,status);});
  server.on("/wit",HTTP_POST,[](){kalibreer(false);});
  server.on("/zwart",HTTP_POST,[](){kalibreer(true);});
  server.on("/instellen",HTTP_POST,instellingen);
  server.begin();
}
void loop() {
  server.handleClient();
  unsigned long nu=millis(), verstreken=nu-vorigeStap;
  if (rijdt && (WiFi.softAPgetStationNum()==0 || nu-laatsteContact>2500)) stop("Telefoonverbinding weg");
  if (verstreken<regelTijd) return;
  vorigeStap=nu;
  if (!leesLijn()) { stop("Sensorlezing mislukt"); return; }
  if (rijdt) {
    if (verstreken>200) stop("Regeling onderbroken");
    else regel(nu,verstreken/1000.0f);
  }
}
