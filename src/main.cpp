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
String bssids[25];
String securities[25];
int channels[25];
int signalDbm[25];
int found = 0;
uint32_t scanVersion = 0;
int selected = -1;
String input = "";
String wifiPassword = "";
String statusText = "Iniciando...";
bool passwordMode = false;
bool connecting = false;
bool connectionEstablished = false;
unsigned long connectStarted = 0;
unsigned long lastScan = 0;
bool scanPending = false;


const char PAGE[] PROGMEM = R"HTML(
<!doctype html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>NETSCOPE</title>
<style>
:root{color-scheme:dark;--bg:#070b14;--panel:#101827;--panel2:#131f31;--line:#26364d;--muted:#91a2bb;--txt:#edf5ff;--a:#55e6bd;--blue:#67b7ff;--warn:#ffd166;--danger:#ff8585;--radius:17px}
*{box-sizing:border-box}
html{scroll-behavior:smooth}
body{margin:0;min-height:100vh;background:radial-gradient(ellipse at 12% -10%,#173b50 0,transparent 34%),radial-gradient(ellipse at 95% 0%,#1b2850 0,transparent 30%),var(--bg);color:var(--txt);font:14px/1.55 Inter,ui-sans-serif,system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",Arial}
main{max-width:1480px;margin:auto;padding:30px clamp(14px,3vw,42px) 42px}
.head{position:relative;display:flex;justify-content:space-between;align-items:center;gap:20px;flex-wrap:wrap;padding:22px 24px;border:1px solid #30445c;border-radius:22px;background:linear-gradient(115deg,rgba(18,37,55,.97),rgba(13,22,39,.96));box-shadow:0 18px 55px #0005;overflow:hidden}
.head:after{content:"";position:absolute;width:260px;height:260px;right:18%;top:-205px;border-radius:50%;background:#55e6bd22;filter:blur(12px);pointer-events:none}
.head>div{position:relative;z-index:1}
h1{margin:0;font-size:30px;line-height:1.1;letter-spacing:3px;font-weight:900}
h1 span{color:var(--a)}
.head p{margin:8px 0 0;color:#9fb3cb;font-size:13px;letter-spacing:.3px}
p{color:var(--muted);margin:3px 0 0}
button,.tab{border:1px solid #344a64;border-radius:11px;padding:10px 15px;background:#1a2a40;color:var(--txt);font-weight:750;font-size:13px;cursor:pointer;transition:transform .16s,border-color .16s,background .16s}
button:hover,.tab:hover{transform:translateY(-1px);border-color:#68d9c1;background:#203950}
button.primary{background:linear-gradient(135deg,#6af0c9,#35cba6);color:#06251d;border:0;box-shadow:0 7px 22px #36d3a333}
button:disabled{opacity:.55;cursor:wait;transform:none}
.controls{display:flex;gap:9px;flex-wrap:wrap;align-items:center}
.controls select{background:#0a1423;color:var(--txt);border:1px solid #344a64;padding:10px 12px;border-radius:11px;font:inherit}
.tabs{display:flex;gap:8px;overflow:auto;margin:20px 0 16px;padding:5px;border:1px solid #22334a;background:#0d1523;border-radius:15px}
.tab{white-space:nowrap;background:transparent;border-color:transparent;color:#9eafc5}
.tab.active{background:#1c3a47;color:#78f0cf;border-color:#326b68;box-shadow:inset 0 0 0 1px #55e6bd18}
.cards{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:13px;margin:16px 0}
.card,.panel{position:relative;min-width:0;background:linear-gradient(145deg,rgba(19,31,49,.98),rgba(13,23,37,.98));border:1px solid #283b53;border-radius:var(--radius);box-shadow:0 10px 28px #0002}
.card{padding:17px 18px;overflow:hidden}
.card:before{content:"";position:absolute;left:0;top:17px;bottom:17px;width:3px;border-radius:0 5px 5px 0;background:var(--a);opacity:.8}
.card:nth-child(4n+2):before{background:var(--blue)}
.card:nth-child(4n+3):before{background:#b197fc}
.card:nth-child(4n):before{background:var(--warn)}
small{display:block;color:#8fa4bd;text-transform:uppercase;letter-spacing:1.15px;font-size:10px;font-weight:800}
.num{font-size:clamp(19px,2vw,27px);line-height:1.25;font-weight:850;letter-spacing:-.5px;margin-top:8px;overflow-wrap:anywhere}
.status{display:flex;align-items:center;gap:9px;color:#b4c5d9;margin:13px 2px 16px;padding:10px 13px;border:1px solid #263b51;border-radius:11px;background:#101d2b;font-size:12px;min-height:40px}
.status:before{content:"";width:7px;height:7px;flex:0 0 7px;border-radius:50%;background:var(--a);box-shadow:0 0 12px #55e6bd99}
.panel{padding:19px;margin:14px 0}
.panel h2{font-size:16px;letter-spacing:.1px;margin:0 0 4px;font-weight:800}
.panel>p{font-size:12px;margin:0 0 14px;color:#8fa2bb}
.chart{width:100%;height:220px;display:block;background:linear-gradient(180deg,#0a1422,#0b1523);border:1px solid #253850;border-radius:13px;margin-top:13px}
.tools{display:flex;gap:9px;flex-wrap:wrap;align-items:center;margin:12px 0}
input{background:#0a1422;border:1px solid #30445d;color:var(--txt);border-radius:11px;padding:11px 13px;min-width:190px;flex:1;font:inherit;outline:none}
input:focus,.controls select:focus{border-color:var(--a);box-shadow:0 0 0 3px #55e6bd19}
.table{padding:0;overflow:auto;border:1px solid #293d55;border-radius:13px;background:#0d1725}
table{border-collapse:collapse;width:100%;min-width:700px}
th,td{text-align:left;padding:13px 14px;border-bottom:1px solid #22334a}
th{position:sticky;top:0;background:#142338;color:#9eb3ca;font-size:10px;letter-spacing:1px;text-transform:uppercase}
td{font-size:12px;color:#dce8f6}
tbody tr:hover{background:#17283a}
tbody tr:last-child td{border-bottom:0}
td.mac{font:11px ui-monospace,SFMono-Regular,Consolas,monospace;color:#a9bfd7}
.bar{height:7px;background:#26394f;border-radius:8px;overflow:hidden;min-width:70px;margin-top:5px}
.bar i{display:block;height:100%;background:linear-gradient(90deg,#3bbd9b,#77efd0);border-radius:8px}
.grid2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}
.channel{display:grid;grid-template-columns:35px 1fr 25px;gap:9px;align-items:center;margin:11px 0;color:#cbd9e9}
.channel .bar{height:12px;margin:0}
.badge{display:inline-block;border:1px solid #31665d;border-radius:7px;padding:3px 8px;background:#173a37;color:#8cf0d2;font-size:11px;font-weight:750}
.quality{font-weight:800}.good{color:#63e6be}.mid{color:#ffd166}.bad{color:#ff8787}
.muted{color:var(--muted)}.metric{font-size:13px;line-height:2}
.hidden{display:none!important}
footer{color:#7489a3;font-size:11px;line-height:1.7;margin:22px 2px 0;padding-top:15px;border-top:1px solid #24344a}
@media(max-width:900px){.cards{grid-template-columns:repeat(2,minmax(0,1fr))}.head{padding:19px}}
@media(max-width:620px){main{padding:13px 10px 28px}.head{border-radius:17px;padding:17px 15px}h1{font-size:25px}.controls{width:100%}.controls button{flex:1}.controls select{flex:1}.tabs{margin:13px 0}.cards{gap:9px}.card{padding:14px 13px}.num{font-size:19px}.panel{padding:14px;margin:11px 0}.chart{height:190px}.grid2{grid-template-columns:1fr}}
</style></head><body><main>
<div class="head"><div><h1>NET<span>SCOPE</span></h1><p>Central de análise Wi-Fi • 2,4 GHz • M5 Cardputer</p></div>
<div class="controls"><button class="primary" id="scanBtn" onclick="startScan()">↻ Nova varredura</button><button id="monitorBtn" onclick="toggleMonitor()">▶ Monitorar</button><select id="interval"><option value="15">15 segundos</option><option value="30" selected>30 segundos</option><option value="60">1 minuto</option><option value="120">2 minutos</option></select></div></div>
<div class="tabs">
<button class="tab active" data-tab="overview">Redes</button><button class="tab" data-tab="channels">Canais</button>
<button class="tab" data-tab="diagnostics">Diagnóstico</button><button class="tab" data-tab="history">Histórico</button>
</div>
<div class="cards">
<div class="card"><small>Redes encontradas</small><div class="num" id="count">—</div></div>
<div class="card"><small>Conexão do Cardputer</small><div class="num" id="state">—</div></div>
<div class="card"><small>Canal do roteador</small><div class="num" id="routerChannel">—</div></div>
<div class="card"><small>Atualização</small><div class="num" id="time">—</div></div><div class="card"><small>Redes abertas</small><div class="num" id="openCount">—</div></div><div class="card"><small>Sinal médio</small><div class="num" id="avgSignal">—</div></div><div class="card"><small>Rede mais forte</small><div class="num" id="strongest">—</div></div></div>
<div class="status" id="status">Carregando painel…</div>
<section class="panel"><h2>Sinal das redes ao longo das varreduras</h2><p>O gráfico acompanha as redes mais fortes detectadas nesta sessão.</p><canvas id="signalChart" class="chart" width="1000" height="190"></canvas><div id="signalLegend" class="muted">Aguardando leituras…</div></section>
<section id="overview">
<div class="tools"><input id="filter" placeholder="Filtrar por nome ou MAC..." oninput="renderNetworks()"><button onclick="downloadCSV()">Exportar CSV</button></div>
<div class="table"><table><thead><tr><th>SSID</th><th>BSSID / MAC</th><th>Canal</th><th>Sinal</th><th>Qualidade</th><th>Segurança</th></tr></thead><tbody id="rows"><tr><td colspan="6">Aguardando…</td></tr></tbody></table></div>
</section>
<section id="channels" class="hidden"><div class="panel"><h2>Espectro Wi-Fi 2,4 GHz</h2><p>Visualização aproximada da sobreposição dos canais detectados. Não é uma medição de interferência.</p><canvas id="spectrumChart" class="chart" width="1000" height="240"></canvas><div id="spectrumLegend" class="muted">Aguardando leitura…</div></div><div class="grid2"><div class="panel"><h2>Ocupação por canal</h2><p>Redes detectadas em cada canal de 2,4 GHz.</p><div id="channelBars" class="muted">Faça uma varredura para analisar.</div></div>
<div class="panel"><h2>Leitura do ambiente</h2><div id="channelAdvice" class="muted">Aguardando redes.</div></div></div></section>
<section id="diagnostics" class="hidden"><div class="grid2">
<div class="panel"><h2>Conexão atual</h2><div id="connectionInfo" class="muted">Aguardando…</div></div>
<div class="panel"><h2>Qualidade do ambiente</h2><div id="environmentInfo" class="muted">Aguardando…</div><div id="wifiMeter" class="metric"></div></div>
</div><div class="panel"><h2>Auditoria de segurança Wi-Fi</h2><p>Verificação passiva do tipo de proteção anunciado por cada ponto de acesso.</p><div id="securitySummary" class="metric muted">Aguardando leitura…</div><div class="table"><table><thead><tr><th>Rede</th><th>Proteção detectada</th><th>Avaliação</th><th>Recomendação</th></tr></thead><tbody id="securityRows"><tr><td colspan="4">Aguardando…</td></tr></tbody></table></div></div></section>
<section id="history" class="hidden"><div class="panel"><h2>Histórico desta sessão</h2><p>Registra a quantidade de redes detectadas a cada atualização enquanto esta página estiver aberta.</p><canvas id="historyChart" class="chart" width="1000" height="190"></canvas><div id="historyStats" class="metric muted">Aguardando leituras…</div><div id="historyInfo" class="muted">Nenhuma leitura ainda.</div></div></section><section class="panel"><h2>Ranking de sinal</h2><p>Pontos de acesso ordenados pelo sinal recebido no último levantamento.</p><div id="signalRanking" class="muted">Aguardando leitura…</div></section>
<section class="panel"><h2>Mapa de cobertura por ambiente</h2><p>Registre o sinal em cada cômodo manualmente; o aparelho não identifica sua localização sozinho.</p><div class="tools"><input id="placeName" placeholder="Ex.: Sala, quarto, cozinha"><button onclick="saveCoverage()">Registrar ponto</button><button onclick="downloadReport()">Baixar relatório</button></div><div id="coverageInfo" class="muted"></div></section><section class="panel"><h2>Comparação de pontos de acesso</h2><div id="compareInfo" class="muted">Aguardando leitura.</div></section><section class="panel"><h2>Alertas de redes novas</h2><div id="alertsInfo" class="muted">Aguardando leitura inicial.</div></section><footer>Scanner passivo de pontos de acesso Wi-Fi 2,4 GHz. Não revela a lista completa de clientes de outras redes, não captura conteúdo e não desconecta dispositivos. Dados do histórico ficam apenas nesta página.</footer>
</main><script>
const $=x=>document.getElementById(x),esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let networks=[],history=[],signalHistory={},coverage=[],knownBssids=[],monitorTimer=null,monitoring=false,lastChartScanVersion=-1;
try{history=JSON.parse(localStorage.getItem("netscope_history")||"[]");signalHistory=JSON.parse(localStorage.getItem("netscope_signal")||"{}");coverage=JSON.parse(localStorage.getItem("netscope_coverage")||"[]");knownBssids=JSON.parse(localStorage.getItem("netscope_bssids")||"[]")}catch(e){history=[];signalHistory={};coverage=[];knownBssids=[]}
document.querySelectorAll('.tab').forEach(b=>b.addEventListener('click',()=>{document.querySelectorAll('.tab').forEach(x=>x.classList.toggle('active',x===b));['overview','channels','diagnostics','history'].forEach(x=>$(x).classList.toggle('hidden',x!==b.dataset.tab));}));
function quality(r){return r>=-50?'Excelente':r>=-60?'Muito boa':r>=-67?'Boa':r>=-75?'Regular':'Fraca'}
function renderMetrics(){
 $("openCount").textContent=networks.filter(n=>String(n.sec).toLowerCase().includes("aberta")).length;
 const avg=networks.length?Math.round(networks.reduce((a,n)=>a+n.rssi,0)/networks.length):null;
 $("avgSignal").textContent=avg===null?"—":avg+" dBm";
 const best=networks.slice().sort((a,b)=>b.rssi-a.rssi)[0];
 $("strongest").textContent=best?(best.ssid||"Rede oculta").slice(0,18)+" "+best.rssi+" dBm":"—";
 const ranked=networks.slice().sort((a,b)=>b.rssi-a.rssi).slice(0,10);
 $("signalRanking").innerHTML=ranked.length?'<div class="table"><table><thead><tr><th>#</th><th>Rede</th><th>Canal</th><th>Sinal</th><th>Qualidade</th><th>Segurança</th></tr></thead><tbody>'+ranked.map((n,i)=>'<tr><td>'+(i+1)+'</td><td>'+esc(n.ssid||"(oculta)")+'</td><td>'+n.ch+'</td><td>'+n.rssi+' dBm</td><td>'+quality(n.rssi)+'</td><td>'+esc(n.sec)+'</td></tr>').join('')+'</tbody></table></div>':"Nenhuma rede detectada.";
}
function renderHistoryChart(){
 const c=$("historyChart"),ctx=c.getContext("2d"),w=c.width,h=c.height;ctx.clearRect(0,0,w,h);
 const vals=history.slice(-60),left=48,right=w-16,top=16,bottom=h-30,max=Math.max(5,...vals.map(v=>v.count));
 ctx.font="12px sans-serif";ctx.fillStyle="#91a1ba";ctx.strokeStyle="#26354d";
 for(let k=0;k<=4;k++){let y=top+k*(bottom-top)/4;ctx.beginPath();ctx.moveTo(left,y);ctx.lineTo(right,y);ctx.stroke();ctx.fillText(String(Math.round(max*(4-k)/4)),5,y+4)}
 if(vals.length){ctx.strokeStyle="#63e6be";ctx.lineWidth=3;ctx.beginPath();vals.forEach((v,i)=>{let x=left+i*(right-left)/Math.max(1,vals.length-1),y=bottom-v.count/max*(bottom-top);if(i===0)ctx.moveTo(x,y);else ctx.lineTo(x,y)});ctx.stroke();ctx.fillStyle="#63e6be";vals.forEach((v,i)=>{let x=left+i*(right-left)/Math.max(1,vals.length-1),y=bottom-v.count/max*(bottom-top);ctx.beginPath();ctx.arc(x,y,3,0,Math.PI*2);ctx.fill()})}
 $("historyStats").textContent=vals.length?"Leituras guardadas: "+history.length+" • Máximo: "+Math.max(...vals.map(v=>v.count))+" redes • Mínimo: "+Math.min(...vals.map(v=>v.count))+" redes":"Ainda não há dados suficientes.";
}
function renderNetworks(){let q=$('filter').value.toLowerCase();let a=networks.filter(n=>(n.ssid+' '+n.bssid).toLowerCase().includes(q));$('rows').innerHTML=a.length?a.map(n=>{let pct=Math.max(0,Math.min(100,2*(n.rssi+100)));return '<tr><td>'+esc(n.ssid||'(oculta)')+'</td><td class="mac">'+esc(n.bssid)+'</td><td>'+n.ch+'</td><td>'+n.rssi+' dBm</td><td><span class="badge">'+quality(n.rssi)+'</span><div class="bar"><i style="width:'+pct+'%"></i></div></td><td>'+esc(n.sec)+'</td></tr>'}).join(''):'<tr><td colspan="6">Nenhuma rede corresponde ao filtro.</td></tr>'}
function renderSignal(){let canvas=$("signalChart"),ctx=canvas.getContext("2d"),w=canvas.width,h=canvas.height;ctx.clearRect(0,0,w,h);ctx.strokeStyle="#26354d";ctx.lineWidth=1;for(let y=0;y<=4;y++){let yy=12+y*(h-30)/4;ctx.beginPath();ctx.moveTo(42,yy);ctx.lineTo(w-12,yy);ctx.stroke();ctx.fillStyle="#91a1ba";ctx.font="12px sans-serif";ctx.fillText(String(-40-y*15)+" dBm",3,yy+4)}let top=Object.entries(signalHistory).sort((a,b)=>Math.max(...b[1].v)-Math.max(...a[1].v)).slice(0,5);let palette=["#63e6be","#74c0fc","#ffd166","#ff8787","#c0aaff"];top.forEach((entry,i)=>{let vals=entry[1].v;if(vals.length<1)return;ctx.strokeStyle=palette[i];ctx.lineWidth=3;ctx.beginPath();vals.forEach((v,j)=>{let x=45+j*(w-65)/Math.max(1,vals.length-1),y=12+((-40-v)/60)*(h-30);if(j===0)ctx.moveTo(x,y);else ctx.lineTo(x,y)});ctx.stroke()});$("signalLegend").textContent=top.length?top.map((x,i)=>x[0]+" ("+x[1].v[x[1].v.length-1]+" dBm)").join(" • "):"Nenhuma leitura de sinal ainda."}
function renderSpectrum(){
 let canvas=$("spectrumChart"),ctx=canvas.getContext("2d"),w=canvas.width,h=canvas.height;
 ctx.clearRect(0,0,w,h);
 const left=48,right=w-18,top=18,bottom=h-34;
 const xMHz=f=>left+(f-2400)/(2485-2400)*(right-left);
 const yDbm=v=>bottom-(v+100)/70*(bottom-top);
 ctx.font="12px sans-serif";ctx.lineWidth=1;ctx.strokeStyle="#26354d";ctx.fillStyle="#91a1ba";
 [-30,-50,-70,-90].forEach(v=>{let y=yDbm(v);ctx.beginPath();ctx.moveTo(left,y);ctx.lineTo(right,y);ctx.stroke();ctx.fillText(v+" dBm",3,y+4)});
 for(let ch=1;ch<=14;ch++){let f=2407+ch*5,x=xMHz(f);ctx.fillText(String(ch),x-4,h-12);if(ch===1||ch===6||ch===11){ctx.strokeStyle="#40516b";ctx.beginPath();ctx.moveTo(x,top);ctx.lineTo(x,bottom);ctx.stroke()}}
 ctx.fillText("Frequência (MHz)",right-105,h-12);
 const palette=["#63e6be","#74c0fc","#ffd166","#ff8787","#c0aaff","#ffa8a8","#8ce99a","#b197fc"];
 const strongest=networks.slice().sort((a,b)=>b.rssi-a.rssi).slice(0,12);
 strongest.forEach((n,i)=>{
  const center=2407+n.ch*5,amp=Math.max(8,Math.min(62,n.rssi+100));
  ctx.beginPath();ctx.lineWidth=2;ctx.strokeStyle=palette[i%palette.length];
  for(let f=center-18;f<=center+18;f+=1){
   let rel=(f-center)/11,shape=Math.max(0,1-rel*rel),signal=-100+amp*shape;
   let x=xMHz(f),y=yDbm(signal);
   if(f===center-18)ctx.moveTo(x,y);else ctx.lineTo(x,y);
  }
  ctx.stroke();
 });
 $("spectrumLegend").textContent=strongest.length?strongest.map((n,i)=>(i+1)+". "+(n.ssid||"Rede oculta")+" • CH "+n.ch+" • "+n.rssi+" dBm").join("  |  "):"Nenhuma rede detectada.";
}
function renderChannels(){let counts={};for(let i=1;i<=14;i++)counts[i]=0;networks.forEach(n=>{if(counts[n.ch]!==undefined)counts[n.ch]++});let max=Math.max(1,...Object.values(counts));renderSpectrum();$('channelBars').innerHTML=Object.entries(counts).filter(([k,v])=>v>0).map(([k,v])=>'<div class="channel"><b>'+k+'</b><div class="bar"><i style="width:'+(v/max*100)+'%"></i></div><span>'+v+'</span></div>').join('')||'Nenhuma rede encontrada.';let ranked=Object.entries(counts).filter(([k])=>[1,6,11].includes(Number(k))).sort((a,b)=>a[1]-b[1]);let best=ranked[0];$('channelAdvice').innerHTML='Redes detectadas: <b>'+networks.length+'</b><br>Redes nos canais 1, 6 e 11: <b>'+ranked.map(x=>x[0]+': '+x[1]).join(' • ')+'</b><br><br>'+(best?'Menor ocupação observada: canal <b>'+best[0]+'</b>. Isso é apenas uma indicação; interferência e redes ocultas também influenciam.':'Faça uma varredura para sugerir canal.')+'<br><br><small>Contagem de pontos de acesso detectados, não medição profissional de interferência.</small>'}
function renderDiagnostics(d){$('connectionInfo').innerHTML='Estado: <b>'+(d.connected?'Conectado':'Desconectado')+'</b><br>IP: <b>'+esc(d.ip||'—')+'</b><br>Canal Wi-Fi: <b>'+(d.wifiChannel||'—')+'</b><br>Sinal do roteador: <b>'+(d.wifiRssi??'—')+' dBm</b><br>Tempo ligado: <b>'+Math.floor((d.uptime||0)/60000)+' min</b>';$('environmentInfo').innerHTML='Redes detectadas: <b>'+networks.length+'</b><br>Redes abertas: <b>'+networks.filter(n=>n.sec==='Aberta').length+'</b><br>Redes protegidas: <b>'+networks.filter(n=>n.sec!=='Aberta').length+'</b><br>Sinal mais forte: <b>'+(networks.length?Math.max(...networks.map(n=>n.rssi))+' dBm':'—')+'</b>'}
function renderSecurity(){
 let counts={open:0,weak:0,modern:0,other:0};
 const rows=networks.map(n=>{
  const s=String(n.sec||"").toUpperCase();
  let level="Protegida",advice="Manter senha forte e firmware atualizado",cls="good";
  if(s.includes("ABERTA")){counts.open++;level="Sem senha";advice="Ativar WPA2-AES ou WPA3";cls="bad"}
  else if(s.includes("WEP")||s==="WPA"){counts.weak++;level="Antiga / fraca";advice="Trocar por WPA2-AES ou WPA3";cls="bad"}
  else if(s.includes("WPA2")||s.includes("WPA3")){counts.modern++;level="Compatível";advice="Preferir WPA3; WPA2-AES também é adequado";cls="good"}
  else {counts.other++;level="Tipo não confirmado";advice="Verificar configuração no roteador";cls="mid"}
  return '<tr><td>'+esc(n.ssid||"(oculta)")+'</td><td>'+esc(n.sec)+'</td><td><span class="quality '+cls+'">'+level+'</span></td><td>'+advice+'</td></tr>';
 });
 $("securitySummary").innerHTML='Sem senha: <b class="bad">'+counts.open+'</b> &nbsp; Proteção antiga/fraca: <b class="bad">'+counts.weak+'</b> &nbsp; WPA2/WPA3: <b class="good">'+counts.modern+'</b> &nbsp; Não identificado: <b>'+counts.other+'</b><br><small>Auditoria baseada apenas no tipo de autenticação anunciado; não testa senhas, invasões ou vulnerabilidades reais.</small>';
 $("securityRows").innerHTML=rows.length?rows.join(""):'<tr><td colspan="4">Nenhuma rede detectada.</td></tr>';
}
function renderWifiMeter(d){let r=Number(d.wifiRssi||0),label=!d.connected?"Desconectado":quality(r),cls=r>=-60?"good":r>=-75?"mid":"bad";$("wifiMeter").innerHTML="Sinal do Cardputer: <span class=\"quality "+cls+"\">"+label+"</span><br>Intensidade: <b>"+(d.connected?r+" dBm":"—")+"</b><br><small>Referência aproximada; paredes, distância e interferência alteram o resultado.</small>"}
function renderCoverage(){ $("coverageInfo").innerHTML=coverage.length?coverage.slice(-25).reverse().map(p=>esc(p.place)+" — "+p.rssi+" dBm — canal "+p.ch+" — "+new Date(p.at).toLocaleString("pt-BR")).join("<br>"):"Nenhum ponto registrado."}
function saveCoverage(){let place=$("placeName").value.trim();if(!place){$("coverageInfo").textContent="Digite o nome do ambiente.";return}let r=networks.slice().sort((a,b)=>b.rssi-a.rssi)[0];if(!r){$("coverageInfo").textContent="Faça uma varredura antes.";return}coverage.push({place:place,rssi:r.rssi,ch:r.ch,ssid:r.ssid,at:Date.now()});coverage=coverage.slice(-200);try{localStorage.setItem("netscope_coverage",JSON.stringify(coverage))}catch(e){}renderCoverage();$("placeName").value=""}
function renderCompare(){let groups={};networks.forEach(n=>{let k=n.ssid||"(rede oculta)";(groups[k]||(groups[k]=[])).push(n)});let rows=Object.entries(groups).filter(x=>x[1].length>1).map(([name,list])=>{list.sort((a,b)=>b.rssi-a.rssi);return "<tr><td>"+esc(name)+"</td><td>"+list.length+"</td><td>"+list[0].rssi+" dBm</td><td>Canal "+list[0].ch+"</td><td>"+esc(list[0].sec)+"</td></tr>"});$("compareInfo").innerHTML=rows.length?"<div class='table'><table><thead><tr><th>SSID</th><th>APs</th><th>Melhor sinal</th><th>Canal</th><th>Proteção</th></tr></thead><tbody>"+rows.join("")+"</tbody></table></div>":"Nenhum SSID repetido nesta leitura."}
function detectNewNetworks(){let current=networks.map(n=>n.bssid).filter(Boolean),old=new Set(knownBssids),fresh=knownBssids.length?networks.filter(n=>n.bssid&&!old.has(n.bssid)):[];if(fresh.length){$("alertsInfo").innerHTML=fresh.map(n=>"Nova rede: <b>"+esc(n.ssid||"(oculta)")+"</b> • "+esc(n.bssid)+" • canal "+n.ch).join("<br>");if("Notification"in window&&Notification.permission==="granted")fresh.forEach(n=>new Notification("NETSCOPE: novo ponto de acesso",{body:(n.ssid||"Rede oculta")+" • canal "+n.ch}))}else $("alertsInfo").textContent=knownBssids.length?"Nenhuma rede nova nesta leitura.":"Leitura inicial salva; novas redes serão sinalizadas na próxima varredura.";knownBssids=current;try{localStorage.setItem("netscope_bssids",JSON.stringify(knownBssids))}catch(e){}}
function toggleMonitor(){if(monitoring){clearInterval(monitorTimer);monitorTimer=null;monitoring=false;$("monitorBtn").textContent="▶ Monitorar";$("status").textContent="Monitoramento pausado."}else{monitoring=true;$("monitorBtn").textContent="Ⅱ Pausar";if("Notification"in window&&Notification.permission==="default")Notification.requestPermission();runAutoScan();monitorTimer=setInterval(runAutoScan,Number($("interval").value)*1000)}}
async function runAutoScan(){if(window.lastStatus&&window.lastStatus.scanning)return;await startScan()}
function downloadReport(){let d=window.lastStatus||{},lines=["NETSCOPE - RELATÓRIO WI-FI","Gerado: "+new Date().toLocaleString("pt-BR"),"Conectado: "+(d.connected?"Sim":"Não"),"IP: "+(d.ip||"—"),"Redes: "+networks.length,"","SSID | BSSID | CANAL | RSSI | SEGURANÇA",...networks.map(n=>[n.ssid,n.bssid,n.ch,n.rssi+" dBm",n.sec].join(" | ")),"","COBERTURA",...coverage.map(p=>p.place+" | "+p.rssi+" dBm | canal "+p.ch)];let a=document.createElement("a");a.href=URL.createObjectURL(new Blob([lines.join("\n")],{type:"text/plain;charset=utf-8"}));a.download="netscope-relatorio.txt";a.click();URL.revokeObjectURL(a.href)}

function downloadCSV(){let lines=[['SSID','BSSID','Canal','RSSI_dBm','Seguranca'].join(';'),...networks.map(n=>[n.ssid,n.bssid,n.ch,n.rssi,n.sec].map(x=>'"'+String(x??'').replace(/"/g,'""')+'"').join(';'))];let a=document.createElement('a');a.href=URL.createObjectURL(new Blob(['\ufeff'+lines.join('\n')],{type:'text/csv;charset=utf-8'}));a.download='netscope-redes.csv';a.click();URL.revokeObjectURL(a.href)}
async function startScan(){const b=$('scanBtn');b.disabled=true;b.textContent='Buscando…';$('status').textContent='Solicitando varredura ao Cardputer…';try{const r=await fetch('/api/scan',{method:'POST',cache:'no-store'});const d=await r.json();$('status').textContent=d.started?'Varredura iniciada. Aguarde a conclusão…':(d.message||'Não foi possível iniciar.');}catch(e){$('status').textContent='Falha ao enviar comando. Verifique a conexão com o Cardputer.';}finally{setTimeout(()=>{b.disabled=false;b.textContent='↻ Nova varredura';},2500)}}
async function update(){try{let d=await(await fetch('/api/status',{cache:'no-store'})).json();networks=d.networks||[];$('state').textContent=d.connected?'Online':'Offline';$('state').style.color=d.connected?'#63e6be':'#ffc078';$('count').textContent=networks.length;$('routerChannel').textContent=d.wifiChannel||'—';$('time').textContent=new Date().toLocaleTimeString('pt-BR');$('status').textContent=d.scanning?'Varredura em andamento…':(d.ip?'Painel local: http://'+d.ip:'Conecte o Cardputer ao Wi-Fi.');renderNetworks();renderMetrics();renderHistoryChart();renderChannels();renderDiagnostics(d);renderWifiMeter(d);renderSecurity();window.lastStatus=d;renderCoverage();renderCompare();if(d.scanVersion!==undefined&&d.scanVersion!==lastChartScanVersion){lastChartScanVersion=d.scanVersion;detectNewNetworks();networks.slice().sort((a,b)=>b.rssi-a.rssi).slice(0,5).forEach(n=>{let key=n.ssid||n.bssid;if(!signalHistory[key])signalHistory[key]={v:[]};signalHistory[key].v.push(n.rssi);signalHistory[key].v=signalHistory[key].v.slice(-30)});history.push({count:networks.length,at:Date.now(),version:d.scanVersion});history=history.slice(-300);try{localStorage.setItem("netscope_history",JSON.stringify(history));localStorage.setItem("netscope_signal",JSON.stringify(signalHistory))}catch(e){}}renderSignal();$('historyInfo').innerHTML=history.map(x=>new Date(x.at).toLocaleTimeString('pt-BR')+' — '+x.count+' redes').reverse().slice(0,30).join('<br>');}catch(e){$('status').textContent='Sem resposta do Cardputer. Confira o IP e a rede Wi-Fi.'}}
update();setInterval(update,5000);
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
  switch(a) {
    case WIFI_AUTH_OPEN: return "Aberta";
    case WIFI_AUTH_WEP: return "WEP (fraca)";
    case WIFI_AUTH_WPA_PSK: return "WPA";
    case WIFI_AUTH_WPA2_PSK: return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2 Enterprise";
    case WIFI_AUTH_WPA3_PSK: return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
    default: return "Protegida (tipo desconhecido)";
  }
}
void cacheScanResults(int n) {
  found = n > 25 ? 25 : (n > 0 ? n : 0);
  scanVersion++;
  for(int i=0;i<found;i++) {
    ssids[i]=WiFi.SSID(i);
    bssids[i]=WiFi.BSSIDstr(i);
    channels[i]=WiFi.channel(i);
    signalDbm[i]=WiFi.RSSI(i);
    securities[i]=securityName(WiFi.encryptionType(i));
  }
}
String makeNetworksJson() {
  String out="[";
  for(int i=0;i<found;i++) {
    if(i) out+=",";
    out+="{\"ssid\":\""+jsonEscape(ssids[i])+"\",";
    out+="\"bssid\":\""+bssids[i]+"\",";
    out+="\"ch\":"+String(channels[i])+",";
    out+="\"rssi\":"+String(signalDbm[i])+",";
    out+="\"sec\":\""+jsonEscape(securities[i])+"\"}";
  }
  out+="]";
  return out;
}
void drawScreen() {
  auto &d=M5Cardputer.Display;

  // Redesenha a tela inteira para impedir que estados diferentes se misturem.
  d.fillScreen(TFT_BLACK);
  d.setTextSize(1);
  d.setTextWrap(false);

  auto line = [&](int y, const String &text, uint16_t color=TFT_WHITE) {
    d.setTextColor(color,TFT_BLACK);
    d.setCursor(4,y);
    String shown=text;
    if(shown.length()>38) shown=shown.substring(0,38);
    d.print(shown);
  };

  line(3,"NETSCOPE 2.4G",TFT_CYAN);

  // Estados com prioridade exclusiva: conectando, senha, conectado ou busca.
  if(connecting) {
    line(25,"CONECTANDO AO WI-FI...",TFT_YELLOW);
    if(selected>=0 && selected<found) line(45,ssids[selected]);
    line(75,statusText,TFT_YELLOW);
    return;
  }

  if(passwordMode) {
    line(22,"Digite a senha Wi-Fi:");
    if(selected>=0 && selected<found) line(38,ssids[selected]);
    String masked="> ";
    for(unsigned i=0;i<input.length() && i<28;i++) masked+="*";
    line(58,masked);
    line(88,"ENTER: conectar");
    line(104,"DEL: apagar");
    return;
  }

  if(connectionEstablished || WiFi.status()==WL_CONNECTED) {
    line(22,"WI-FI CONECTADO",TFT_GREEN);
    if(selected>=0 && selected<found) line(38,ssids[selected]);
    line(56,"ENDERECO IP:",TFT_CYAN);
    line(73,WiFi.localIP().toString(),TFT_GREEN);
    line(91,"Sinal: "+String(WiFi.RSSI())+" dBm");
    line(105,"Canal: "+String(WiFi.channel()));
    line(121,"Abra esse IP no navegador",TFT_YELLOW);
    return;
  }

  line(20,"Redes encontradas: "+String(found));
  int limit=found<4?found:4;
  for(int i=0;i<limit;i++) {
    String name=ssids[i];
    if(name.length()>27) name=name.substring(0,27);
    line(36+i*14,String(i+1)+") "+name);
  }
  line(96,"Digite numero + ENTER",TFT_CYAN);
  line(110,"R: nova busca");
  line(124,statusText,TFT_YELLOW);
}
void scanNetworks() {
  connectionEstablished=false;
  passwordMode=false;
  input="";
  statusText="Iniciando busca...";
  drawScreen();
  WiFi.mode(WIFI_STA);
  WiFi.scanDelete();
  int result=WiFi.scanNetworks(true,true); // busca assincrona: nao bloqueia o loop
  if(result==WIFI_SCAN_FAILED) {
    scanPending=false;
    statusText="Falha na busca Wi-Fi";
  } else {
    scanPending=true;
    statusText="Buscando redes...";
  }
  drawScreen();
}
void processScanResult() {
  if(!scanPending) return;
  int result=WiFi.scanComplete();
  if(result>=0) {
    cacheScanResults(result);
    WiFi.scanDelete();
    scanPending=false;
    lastScan=millis();
    statusText=String(found)+" redes encontradas";
    drawScreen();
  } else if(result==WIFI_SCAN_FAILED) {
    scanPending=false;
    statusText="Busca falhou. Pressione R.";
    drawScreen();
  }
}
void startConnection() {
  if(selected<0 || selected>=found) { statusText="Numero invalido"; drawScreen(); return; }
  wifiPassword=input;
  connecting=true;
  connectionEstablished=false;
  passwordMode=false;
  statusText="Aguarde...";
  drawScreen();
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssids[selected].c_str(),wifiPassword.c_str());
  connectStarted=millis();
}
void setup() {
  Serial.begin(115200);
  auto cfg=M5.config();
  M5Cardputer.begin(cfg,true);
  M5Cardputer.Display.setRotation(0); // landscape nativo no M5GFX atual
  M5Cardputer.Display.setTextSize(1);
  statusText="NETSCOPE iniciando...";
  drawScreen();                 // mostra vida imediatamente, antes do Wi-Fi
  WiFi.mode(WIFI_STA);
  scanNetworks();               // busca assincrona; setup continua sem esperar

  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html; charset=utf-8",PAGE);});
  server.on("/api/scan",HTTP_POST,[]{
    if(WiFi.scanComplete()==WIFI_SCAN_RUNNING) {
      server.send(409,"application/json","{\"started\":false,\"message\":\"Varredura ja em andamento\"}");
      return;
    }
    WiFi.scanDelete();
    int result=WiFi.scanNetworks(true,true);
    if(result==WIFI_SCAN_FAILED) {
      server.send(500,"application/json","{\"started\":false,\"message\":\"Falha ao iniciar varredura\"}");
      return;
    }
    server.send(202,"application/json","{\"started\":true}");
  });
  server.on("/api/status",HTTP_GET,[]{
    processScanResult();
    bool ok=WiFi.status()==WL_CONNECTED;
    String body="{\"connected\":";
    body+=ok?"true":"false";
    body+=",\"ip\":\""+(ok?WiFi.localIP().toString():String(""))+"\",";
    body+="\"scanning\":"+String(WiFi.scanComplete()==WIFI_SCAN_RUNNING?"true":"false")+",";
    body+="\"wifiChannel\":"+String(ok?WiFi.channel():0)+",";
    body+="\"wifiRssi\":"+String(ok?WiFi.RSSI():0)+",";
    body+="\"uptime\":"+String(millis())+",";
    body+="\"scanVersion\":"+String(scanVersion)+",";
    body+="\"networks\":"+makeNetworksJson()+"}";
    server.send(200,"application/json",body);
  });
  server.begin();
}
void loop() {
  M5Cardputer.update();
  server.handleClient();
  processScanResult();

  if(connecting) {
    if(WiFi.status()==WL_CONNECTED) {
      connecting=false;
      connectionEstablished=true;
      passwordMode=false;
      input="";
      statusText="Painel web ativo";
      drawScreen();
    } else if(millis()-connectStarted>18000) {
      connecting=false;
      statusText="Falhou. Confira a senha.";
      input="";
      scanNetworks();
    }
  }

  // Quando conectado, mantém exclusivamente a tela de conexão.
  // Não deixa teclas do Cardputer reabrirem o menu antigo de redes.
  if(connectionEstablished && !connecting) {
    delay(5);
    return;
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
