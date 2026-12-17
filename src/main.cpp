#include <Arduino.h>
#include <M5Cardputer.h>
#include <WiFi.h>
#include <WebServer.h>

// NETSCOPE - M5Stack Cardputer / ESP32-S3
// UI on the Cardputer: scan, select an AP by number, enter its password.
// After connection, the Cardputer hosts a local web dashboard.
// Passive AP scanning only. No deauthentication or packet injection.

WebServer server(80);
String ssids[25];
int found = 0;
int selected = -1;
String input = "";
String wifiPassword = "";
String statusText = "Iniciando...";
bool passwordMode = false;
bool connecting = false;
unsigned long connectStarted = 0;
unsigned long lastScan = 0;
bool webScanning = false;

const char PAGE[] PROGMEM = R"HTML(
<!doctype html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>NETSCOPE</title>
<style>
:root{color-scheme:dark;--bg:#080d18;--panel:#111a2b;--line:#26354d;--muted:#91a1ba;--txt:#eef4ff;--a:#63e6be}
*{box-sizing:border-box}body{margin:0;background:linear-gradient(140deg,#14233b,#080d18 55%);color:var(--txt);font:15px system-ui,Arial}
main{max-width:1050px;margin:auto;padding:24px 16px}.head{display:flex;justify-content:space-between;align-items:center;gap:12px;flex-wrap:wrap}
h1{margin:0;font-size:27px;letter-spacing:2px}h1 span{color:var(--a)}p{color:var(--muted);margin:3px 0 0}
button{border:0;border-radius:10px;padding:11px 15px;background:var(--a);font-weight:800;color:#06251c}
.cards{display:grid;grid-template-columns:repeat(3,1fr);gap:12px;margin:22px 0}
.card,.table{background:var(--panel);border:1px solid var(--line);border-radius:13px;padding:15px}
small{color:var(--muted);text-transform:uppercase;letter-spacing:1px}.num{font-size:24px;font-weight:800;margin-top:4px}
.table{padding:0;overflow:auto}table{border-collapse:collapse;width:100%;min-width:680px}
th,td{text-align:left;padding:12px;border-bottom:1px solid var(--line)}th{font-size:12px;color:var(--muted);text-transform:uppercase}
td.mac{font:12px monospace;color:#c1cee0}.status{margin:12px 0;color:var(--muted);font-size:13px}
footer{color:var(--muted);font-size:12px;margin-top:15px}
@media(max-width:600px){.cards{grid-template-columns:1fr 1fr}.card:last-child{grid-column:span 2}}
</style></head><body><main>
<div class="head"><div><h1>NET<span>SCOPE</span></h1><p>Scanner passivo Wi-Fi 2,4 GHz • Cardputer</p></div><button id="scanBtn" onclick="startScan()">Nova varredura</button></div>
<div class="cards"><div class="card"><small>Redes encontradas</small><div class="num" id="count">—</div></div>
<div class="card"><small>Cardputer</small><div class="num" id="state" style="font-size:17px">Conectando</div></div>
<div class="card"><small>Atualizado</small><div class="num" id="time" style="font-size:17px">—</div></div></div>
<div class="status" id="status">Carregando…</div>
<div class="table"><table><thead><tr><th>SSID</th><th>BSSID / MAC</th><th>Canal</th><th>Sinal</th><th>Segurança</th></tr></thead><tbody id="rows"><tr><td colspan="5">Aguardando…</td></tr></tbody></table></div>
<footer>Varredura passiva de pontos de acesso. Não desconecta dispositivos nem identifica todos os clientes ligados a cada rede.</footer>
</main><script>
const $=x=>document.getElementById(x),esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
async function startScan(){const b=$('scanBtn');b.disabled=true;b.textContent='Buscando...';$('status').textContent='Solicitando nova varredura...';try{const r=await fetch('/api/scan',{method:'POST'});const d=await r.json();$('status').textContent=d.started?'Varredura iniciada. Aguarde...':(d.message||'Não foi possível iniciar.');}catch(e){$('status').textContent='Falha ao iniciar a varredura.';}finally{setTimeout(()=>{b.disabled=false;b.textContent='Nova varredura';},1800);}}
async function update(){try{let d=await(await fetch('/api/status',{cache:'no-store'})).json();
$('state').textContent=d.connected?'Conectado':'Sem Wi-Fi';$('state').style.color=d.connected?'#63e6be':'#ffb86b';
$('status').textContent=d.scanning?'Nova varredura em andamento...':(d.ip?'Painel local: http://'+d.ip:'Conecte o Cardputer ao Wi-Fi pelo teclado.');
$('count').textContent=d.networks.length;$('time').textContent=new Date().toLocaleTimeString('pt-BR');
$('rows').innerHTML=d.networks.length?d.networks.map(n=>`<tr><td>${esc(n.ssid||'(oculta)')}</td><td class="mac">${esc(n.bssid)}</td><td>${n.ch}</td><td>${n.rssi} dBm</td><td>${esc(n.sec)}</td></tr>`).join(''):'<tr><td colspan="5">Nenhuma rede encontrada.</td></tr>';
}catch(e){$('status').textContent='Falha ao consultar o Cardputer.'}}
update();setInterval(update,2500);
</script></body></html>)HTML";

String jsonEscape(const String& s) {
  String out;
  for (size_t i=0;i<s.length();i++) {
    char c=s[i];
    if(c=='"' || c=='\\'){out+='\\';out+=c;}
    else if(c=='\n') out+="\\n";
    else if((uint8_t)c>=32) out+=c;
  }
  return out;
}
String securityName(wifi_auth_mode_t a) {
  return a==WIFI_AUTH_OPEN ? "Aberta" : "Protegida";
}
String makeNetworksJson() {
  int n=WiFi.scanComplete();
  if(n<0) return "[]";
  String out="[";
  for(int i=0;i<n;i++){
    if(i) out+=",";
    out+="{\"ssid\":\""+jsonEscape(WiFi.SSID(i))+"\",";
    out+="\"bssid\":\""+WiFi.BSSIDstr(i)+"\",";
    out+="\"ch\":"+String(WiFi.channel(i))+",";
    out+="\"rssi\":"+String(WiFi.RSSI(i))+",";
    out+="\"sec\":\""+securityName(WiFi.encryptionType(i))+"\"}";
  }
  out+="]";
  return out;
}
void drawScreen() {
  auto &d=M5Cardputer.Display;
  d.fillScreen(TFT_BLACK);
  d.setTextColor(TFT_WHITE,TFT_BLACK);
  d.setTextSize(1);
  d.setCursor(3,2); d.setTextColor(TFT_CYAN); d.println("NETSCOPE 2.4G");
  d.setTextColor(TFT_WHITE);
  if(passwordMode) {
    d.println("Digite a senha Wi-Fi:");
    d.println(ssids[selected]);
    d.println("");
    d.print("> ");
    for(unsigned i=0;i<input.length();i++) d.print("*");
    d.println("");
    d.println("ENTER=conectar  DEL=apagar");
  } else if(connecting) {
    d.println("Conectando ao Wi-Fi...");
    d.println(ssids[selected]);
    d.println("");
    d.println(statusText);
  } else {
    d.println("Redes encontradas:");
    int limit = found < 5 ? found : 5;
    for(int i=0;i<limit;i++) {
      d.printf("%d) ",i+1);
      String name=ssids[i];
      if(name.length()>17) name=name.substring(0,17);
      d.println(name);
    }
    d.println("");
    d.println("Digite o numero + ENTER");
    d.println("R = nova busca");
    d.println(statusText);
  }
}
void scanNetworks() {
  statusText="Buscando redes...";
  drawScreen();
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false,false);
  int n=WiFi.scanNetworks(false,true);
  found=n>25?25:(n>0?n:0);
  for(int i=0;i<found;i++) ssids[i]=WiFi.SSID(i);
  WiFi.scanDelete();
  lastScan=millis();
  statusText=String(found)+" redes encontradas";
  input="";
  passwordMode=false;
  drawScreen();
}
void startConnection() {
  if(selected<0 || selected>=found) { statusText="Numero invalido"; drawScreen(); return; }
  wifiPassword=input;
  connecting=true;
  passwordMode=false;
  statusText="Aguarde...";
  drawScreen();
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssids[selected].c_str(),wifiPassword.c_str());
  connectStarted=millis();
}
void setup() {
  auto cfg=M5.config();
  M5Cardputer.begin(cfg,true);
  M5Cardputer.Display.setRotation(0);
  M5Cardputer.Display.setTextSize(1);
  WiFi.mode(WIFI_STA);
  scanNetworks();

  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html; charset=utf-8",PAGE);});
  server.on("/api/scan",HTTP_POST,[]{
    if(WiFi.scanComplete()==WIFI_SCAN_RUNNING || webScanning) {
      server.send(409,"application/json","{\"started\":false,\"message\":\"Varredura ja em andamento\"}");
      return;
    }
    WiFi.scanDelete();
    int result=WiFi.scanNetworks(true,true);
    if(result==WIFI_SCAN_FAILED) {
      webScanning=false;
      server.send(500,"application/json","{\"started\":false,\"message\":\"Falha ao iniciar varredura\"}");
      return;
    }
    webScanning=true;
    server.send(202,"application/json","{\"started\":true}");
  });
  server.on("/api/status",HTTP_GET,[]{
    bool ok=WiFi.status()==WL_CONNECTED;
    String body="{\"connected\":";
    body+=ok?"true":"false";
    body+=",\"ip\":\""+(ok?WiFi.localIP().toString():String(""))+"\",";
    body+="\"scanning\":"+String((WiFi.scanComplete()==WIFI_SCAN_RUNNING || webScanning)?"true":"false")+",";
    body+="\"networks\":"+makeNetworksJson()+"}";
    server.send(200,"application/json",body);
  });
  server.begin();
}
void loop() {
  M5Cardputer.update();
  server.handleClient();

  if(webScanning) {
    int scanResult=WiFi.scanComplete();
    if(scanResult>=0) {
      webScanning=false;
      lastScan=millis();
    } else if(scanResult==WIFI_SCAN_FAILED) {
      webScanning=false;
    }
  }

  if(connecting) {
    if(WiFi.status()==WL_CONNECTED) {
      connecting=false;
      statusText="Conectado! IP:";
      drawScreen();
      M5Cardputer.Display.setTextColor(TFT_GREEN);
      M5Cardputer.Display.println(WiFi.localIP().toString());
    } else if(millis()-connectStarted>18000) {
      connecting=false;
      statusText="Falhou. Confira a senha.";
      input="";
      scanNetworks();
    }
  }

  if(M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
    auto keys=M5Cardputer.Keyboard.keysState();
    if(!connecting) {
      if(passwordMode) {
        for(auto c:keys.word) input+=c;
        if(keys.del && input.length()) input.remove(input.length()-1);
        if(keys.enter) { startConnection(); }
        else drawScreen();
      } else {
        for(auto c:keys.word) {
          if(c>='0' && c<='9') input+=c;
          else if(c=='r' || c=='R') { scanNetworks(); }
        }
        if(keys.del && input.length()) input.remove(input.length()-1);
        if(keys.enter) {
          int idx=input.toInt()-1;
          input="";
          if(idx>=0 && idx<found) {
            selected=idx; passwordMode=true; drawScreen();
          } else { statusText="Numero invalido"; drawScreen(); }
        } else drawScreen();
      }
    }
  }
  delay(5);
}
