/*
 * ESP8266 NodeMCU v2 + MAX7219 (8x8 x 4) + OLED
 * 30 Cool Animations + Web Control Panel
 *   MAX7219: DIN=D7, CLK=D4, CS=D8
 *   OLED:    SDA=D5, SCL=D6
 */

#include <MD_MAX72xx.h>
#include <Wire.h>
#include "SSD1306Wire.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ── WiFi ──────────────────────────────────────────
const char* ssid     = "MIHO-2.4G";
const char* password = "20140312";

// ── Hardware ──────────────────────────────────────
#define HARDWARE_TYPE MD_MAX72XX::ICSTATION_HW
#define MAX_DEVICES 4
#define CLK_PIN  D4
#define DATA_PIN D7
#define CS_PIN   D8
#define OLED_SDA D5
#define OLED_SCL D6

MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
SSD1306Wire oled(0x3c, OLED_SDA, OLED_SCL);
ESP8266WebServer server(80);

// ── Settings ──────────────────────────────────────
#define NUM_MODES 30

// Per-animation panel order: panelOrders[mode][visual_slot] = device_index
int  panelOrders[NUM_MODES][4] = {
  {0,1,2,3}, {3,2,1,0}, {3,2,1,0}, {0,1,2,3}, {3,2,1,0}, {0,1,2,3},
  {3,2,1,0}, {3,2,1,0}, {0,1,2,3}, {3,2,1,0}, {3,2,1,0}, {0,1,2,3},
  {0,1,2,3}, {0,1,2,3}, {3,2,1,0}, {3,2,1,0}, {0,1,2,3}, {3,2,1,0},
  {3,2,1,0}, {0,1,2,3}, {3,2,1,0}, {3,2,1,0}, {3,2,1,0}, {3,2,1,0},
  {0,2,1,3}, {3,2,1,0}, {0,1,2,3}, {3,2,1,0}, {3,2,1,0}, {3,2,1,0}
};
bool panelFlips[NUM_MODES][4] = {
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false},
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false},
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false},
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false},
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false},
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false},
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false},
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false},
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false},
  {false,false,false,false}, {false,false,false,false}, {false,false,false,false}
};

int      brightness   = 5;
uint32_t modeDuration = 10000;
uint8_t  currentMode  = 0;
bool     autoPlay     = true;
bool     repeatMode   = false;

// ── Runtime state ─────────────────────────────────
uint32_t lastUpdate    = 0;
uint32_t frameInterval = 100;
uint32_t modeStartTime = 0;
bool     showingIP     = false;
uint32_t ipShowStart   = 0;
uint8_t  aniGen        = 0; // increment → all animations reset to frame 0
bool     showNumMode  = false;
uint32_t showNumStart = 0;
#define  IP_SHOW_MS    5000
#define  SHOWNUM_MS    5000

const char* modeNamesEng[] = {
  "Matrix Rain","Firework","Spiral","Heart Pulse","Bouncing Ball",
  "Starfield","Wave","Knight Rider","DNA Helix","Rain",
  "Snake","Expanding Box","Random Fill","Radar Scan","Clock Sweep",
  "Zig Zag","Tetris","Loading Bar","Heartbeat","Rotating Bar",
  "Noise","Curtain","Warp Drive","Pacman","Growing Tree",
  "Sand Fall","Diagonal Move","Cross Move","Ripple","Sparkle"
};

// ── Panel remapping (per current animation) ────────
void sPoint(int y, int x, bool s) {
  if (x < 0 || x >= 32 || y < 0 || y >= 8) return;
  int p = x / 8;
  int dev = panelOrders[currentMode][p];
  int lx = x % 8;
  if (panelFlips[currentMode][p]) lx = 7 - lx;
  mx.setPoint(y, dev * 8 + lx, s);
}

// Raw sPoint for calibration numbers (fixes mirroring during calibration)
void sPointRaw(int y, int x, bool s) {
  if (x < 0 || x >= 32 || y < 0 || y >= 8) return;
  mx.setPoint(y, (x / 8) * 8 + (7 - (x % 8)), s);
}

// ── OLED ──────────────────────────────────────────
void showIPOnOLED() {
  oled.clear();
  oled.setFont(ArialMT_Plain_10);
  oled.setTextAlignment(TEXT_ALIGN_CENTER);
  oled.drawString(64, 0, "WiFi Connected!");
  oled.drawHorizontalLine(0, 14, 128);
  oled.setFont(ArialMT_Plain_16);
  oled.drawString(64, 18, WiFi.localIP().toString());
  oled.setFont(ArialMT_Plain_10);
  oled.drawString(64, 40, String(ssid));
  oled.drawString(64, 53, String(WiFi.RSSI()) + " dBm");
  oled.display();
}

void updateOLED(int idx) {
  if (showingIP) return;
  uint32_t elapsed = (millis() - modeStartTime) / 1000;
  uint32_t total   = modeDuration / 1000;
  if (elapsed > total) elapsed = total;
  oled.clear();
  oled.setFont(ArialMT_Plain_10);
  oled.setTextAlignment(TEXT_ALIGN_LEFT);
  oled.drawString(0, 0, "Animation");
  oled.setTextAlignment(TEXT_ALIGN_RIGHT);
  char buf[20]; sprintf(buf, "[ %02d / %02d ]", idx + 1, NUM_MODES);
  oled.drawString(128, 0, buf);
  oled.drawHorizontalLine(0, 15, 128);
  oled.setFont(ArialMT_Plain_16);
  oled.setTextAlignment(TEXT_ALIGN_CENTER);
  oled.drawString(64, 20, modeNamesEng[idx]);
  oled.drawProgressBar(14, 44, 100, 7, (elapsed * 100) / total);
  oled.setFont(ArialMT_Plain_10);
  oled.drawString(64, 53, "Progress: " + String(elapsed) + "s / " + String(total) + "s");
  oled.display();
}

// ── Web page ──────────────────────────────────────
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ko"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>LED Matrix Control</title>
<script src="https://unpkg.com/lucide@latest"></script>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,BlinkMacSystemFont,sans-serif;background:#0d0d0d;color:#eee;padding:14px}
.wrap{max-width:960px;margin:auto}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;align-items:start}
@media(max-width:640px){.grid{grid-template-columns:1fr}}
h1{color:#00ff88;font-size:19px;margin-bottom:14px;display:flex;align-items:center;gap:8px}
.card{background:#181818;border-radius:10px;padding:14px;margin-bottom:10px;border:1px solid #222}
.card h2{color:#555;font-size:10px;text-transform:uppercase;letter-spacing:1px;margin-bottom:10px;display:flex;align-items:center;gap:6px}
.row{display:flex;justify-content:space-between;align-items:center;padding:3px 0;font-size:13px}
.val{color:#00ff88;font-family:monospace}
.panels{display:flex;gap:6px;margin-bottom:8px}
.pbox{flex:1;background:#1e1e1e;border:2px solid #333;border-radius:8px;text-align:center;padding:8px 4px;cursor:pointer;font-size:10px;line-height:1.3;color:#ff4444;user-select:none;transition:.15s;position:relative;min-height:56px}
.pbox.flipped{border-color:#0088ff;background:#001a33}
.pbox.sel{border-color:#ffcc00;background:#1a1800;box-shadow:0 0 8px #ffcc00}
.pbox.numshow{border-color:#ff2222}
.fbtn{position:absolute;top:-8px;right:-8px;width:22px;height:22px;background:#333;color:#eee;border-radius:50%;border:2px solid #555;cursor:pointer;display:flex;align-items:center;justify-content:center;font-size:11px;z-index:10;transition:.15s}
.fbtn:hover{background:#0088ff;border-color:#fff}
.pbox.flipped .fbtn{background:#0088ff;border-color:#fff;color:#fff}
.hint{font-size:11px;color:#444;margin-bottom:8px}
.cpbtn{width:100%;padding:8px;background:#0a1f14;color:#00ff88;border:1px solid #00ff88;border-radius:6px;cursor:pointer;font-size:12px;transition:.15s;display:flex;align-items:center;justify-content:center;gap:6px}
.cpbtn.ok{background:#00ff88;color:#000}
.srow{display:flex;gap:10px;align-items:center;margin-top:4px}
.srow input[type=range]{flex:1;accent-color:#00ff88}
.sv{color:#00ff88;font-family:monospace;min-width:36px;text-align:right;font-size:13px}
select{width:100%;background:#1e1e1e;color:#eee;border:1px solid #333;border-radius:6px;padding:8px;font-size:13px;margin-bottom:8px}
.btns{display:flex;gap:6px;margin-top:6px}
.btn{flex:1;padding:9px;border-radius:6px;border:none;cursor:pointer;font-size:13px;font-weight:600;transition:.15s;display:flex;align-items:center;justify-content:center;gap:5px}
.play{background:#00ff88;color:#000}.play:active{background:#00cc66}
.tog{background:#1e1e1e;color:#555;border:1px solid #333}.tog.on{background:#0a1f14;color:#00ff88;border-color:#00ff88}
.cur{font-size:11px;color:#444;margin-top:8px}.cur span{color:#00ff88}
.panel-label{font-size:12px;color:#555;margin-bottom:6px}
.panel-label span{color:#00ff88}
#pv{display:block;border-radius:6px;width:100%;height:auto;image-rendering:pixelated}
</style></head><body>
<div class="wrap"><h1><i data-lucide="sliders-horizontal" style="width:20px;height:20px"></i> LED Matrix Control</h1>
<div class="grid"><div>

<div class="card"><h2><i data-lucide="wifi" style="width:14px;height:14px"></i> 네트워크</h2>
<div class="row"><span>IP 주소</span><span class="val" id="ip">-</span></div>
<div class="row"><span>SSID</span><span class="val" id="ssid">-</span></div>
<div class="row"><span>신호</span><span class="val" id="rssi">-</span></div>
</div>

<div class="card"><h2><i data-lucide="play-circle" style="width:14px;height:14px"></i> 재생 모드</h2>
<div class="btns">
<button class="btn tog on" id="bauto" onclick="setAuto(true)"><i data-lucide="repeat" style="width:14px;height:14px"></i> 전체 자동</button>
<button class="btn tog" id="bsingle" onclick="setAuto(false)"><i data-lucide="play" style="width:14px;height:14px"></i> 선택 재생</button>
</div>
<div class="btns" style="margin-top:6px">
<button class="btn tog" id="brep" onclick="toggleRepeat()"><i data-lucide="refresh-cw" style="width:14px;height:14px"></i> 반복 재생</button>
</div>
</div>

<div class="card"><h2><i data-lucide="clapperboard" style="width:14px;height:14px"></i> 애니메이션</h2>
<select id="asel" onchange="onAniChange()"></select>
<div class="btns">
<button class="btn play" onclick="playNow()"><i data-lucide="play" style="width:14px;height:14px"></i> 재생</button>
</div>
<div class="cur">현재: <span id="ca">-</span></div>
</div>

<div class="card"><h2><i data-lucide="monitor" style="width:14px;height:14px"></i> 미리보기</h2>
<canvas id="pv" width="384" height="96"></canvas>
</div>

</div><div>

<div class="card"><h2><i data-lucide="layout-grid" style="width:14px;height:14px"></i> 패널 순서 교정</h2>
<p class="panel-label">편집 중: <span id="editLabel">-</span></p>
<p class="hint">패널 클릭 선택 → 다른 패널 클릭으로 위치 교환</p>
<div class="panels" id="pr"></div>
<button class="cpbtn" id="snb" onclick="showNumbers()" style="margin-bottom:6px"><i data-lucide="hash" style="width:14px;height:14px"></i> 번호 표시 (5초)</button>
<button class="cpbtn" id="cpb" onclick="copyCode()"><i data-lucide="clipboard-copy" style="width:14px;height:14px"></i> 전체 코드 복사</button>
</div>

<div class="card"><h2><i data-lucide="sun" style="width:14px;height:14px"></i> LED 밝기</h2>
<div class="srow">
<input type="range" id="br" min="0" max="15" value="5" oninput="setBr(this.value)">
<span class="sv" id="bv">5</span>
</div></div>

<div class="card"><h2><i data-lucide="timer" style="width:14px;height:14px"></i> 재생 시간 (초)</h2>
<div class="srow">
<input type="range" id="dur" min="3" max="60" value="10" oninput="setDur(this.value)">
<span class="sv" id="dv">10s</span>
</div></div>

<div class="card"><h2><i data-lucide="gauge" style="width:14px;height:14px"></i> 속도 (FPS)</h2>
<div class="srow">
<input type="range" id="fpr" min="1" max="60" value="10" oninput="setFps(this.value)">
<span class="sv" id="fv">10</span>
</div></div>

</div></div></div>
<script>
lucide.createIcons();
const KR=["매트릭스 레인","불꽃놀이","회오리 바람","두근거리는 하트","통통 튀는 공","밤하늘의 별","물결치는 파도","전격 Z작전","DNA 나선","소나기","기어가는 뱀","커지는 사각형","랜덤 채우기","레이더 스캔","시계 바늘","지그재그","테트리스 블록","로딩 바","심박수 그래프","회전하는 막대","랜덤 노이즈","커튼 열기","워프 드라이브","팩맨","자라나는 나무","모래시계","사선 이동","십자 이동","원형 파동","마지막 축제"];
const EN=["Matrix Rain","Firework","Spiral","Heart Pulse","Bouncing Ball","Starfield","Wave","Knight Rider","DNA Helix","Rain","Snake","Expanding Box","Random Fill","Radar Scan","Clock Sweep","Zig Zag","Tetris","Loading Bar","Heartbeat","Rotating Bar","Noise","Curtain","Warp Drive","Pacman","Growing Tree","Sand Fall","Diagonal Move","Cross Move","Ripple","Sparkle"];
let allOrders=Array.from({length:30},()=>[0,1,2,3]);
let allFlips=Array.from({length:30},()=>[false,false,false,false]);
let editMode=0,swapSel=-1,showingNums=false,lastActionTime=0;
const sel=document.getElementById('asel');
KR.forEach((n,i)=>{const o=document.createElement('option');o.value=i;o.textContent=(i+1)+'. '+n+' / '+EN[i];sel.appendChild(o);});
  var onAniChange = function(){editMode=parseInt(sel.value);swapSel=-1;document.getElementById('editLabel').textContent=(editMode+1)+'. '+KR[editMode];buildPanels();startPv(editMode);}
  var buildPanels = function(){
  const pr=document.getElementById('pr');pr.innerHTML='';
  const ord=allOrders[editMode],f=allFlips[editMode];
  ord.forEach((dev,i)=>{
    const d=document.createElement('div');
    let cls='pbox';
    if(f[i])cls+=' flipped';
    if(swapSel===i)cls+=' sel';
    if(showingNums)cls+=' numshow';
    d.className=cls;
    if(showingNums){
      d.innerHTML='<div style="color:#ff2222;font-weight:bold;font-size:28px;line-height:1">'+(dev+1)+'</div><div style="font-size:9px;opacity:0.5;margin-top:2px">HW '+(dev+1)+'</div>';
    }else{
      d.innerHTML='<div style="color:#00ff88;font-weight:bold;font-size:16px">P'+(dev+1)+'</div>'+
        '<div style="font-size:9px;opacity:0.5;margin-top:2px">Slot '+(i+1)+(f[i]?' ⇄':'')+'</div>'+
        '<div class="fbtn" title="좌우 반전" data-fi="'+i+'">⇄</div>';
      d.querySelector('.fbtn').addEventListener('click',function(e){
        e.stopPropagation();lastActionTime=Date.now();
        allFlips[editMode][i]=!allFlips[editMode][i];buildPanels();sendPanels();
      });
      d.addEventListener('click',function(){
        if(swapSel<0){
          swapSel=i;
          buildPanels();
        }else{
          lastActionTime=Date.now();
          const oi=swapSel;
          if(oi!==i){
            const tO=ord[oi];ord[oi]=ord[i];ord[i]=tO;
            const tF=f[oi];f[oi]=f[i];f[i]=tF;
            sendPanels();
          }
          swapSel=-1;
          buildPanels();
        }
      });
    }
    pr.appendChild(d);
  });
}
  var sendPanels = function(){const ord=allOrders[editMode],f=allFlips[editMode];fetch('/api/panels?mode='+editMode+'&o='+ord.join(',')+'&f='+f.map(v=>v?1:0).join(','));}
  var copyCode = function(){
  const lO=allOrders.map(o=>'  {'+o.join(',')+'}');
  const lF=allFlips.map(f=>'  {'+f.map(v=>v?'true':'false').join(',')+'}');
  const code='int panelOrders[30][4] = {\n'+lO.join(',\n')+'\n};\n\nbool panelFlips[30][4] = {\n'+lF.join(',\n')+'\n};';
  if(navigator.clipboard){navigator.clipboard.writeText(code).then(()=>cpOk()).catch(()=>cpFall(code));}else{cpFall(code);}
}
  var cpOk = function(){const b=document.getElementById('cpb');b.innerHTML='<i data-lucide="check" style="width:14px;height:14px"></i> 복사됨!';b.classList.add('ok');lucide.createIcons();setTimeout(()=>{b.innerHTML='<i data-lucide="clipboard-copy" style="width:14px;height:14px"></i> 전체 코드 복사';b.classList.remove('ok');lucide.createIcons();},2000);}
  var cpFall = function(c){const t=document.createElement('textarea');t.value=c;t.style.cssText='position:absolute;left:-9999px';document.body.appendChild(t);t.select();try{document.execCommand('copy');}catch(e){}document.body.removeChild(t);cpOk();}
  var setBr = function(v){lastActionTime=Date.now();document.getElementById('bv').textContent=v;fetch('/api/brightness?v='+v);}
  var setDur = function(v){lastActionTime=Date.now();document.getElementById('dv').textContent=v+'s';fetch('/api/duration?v='+v);}
let pvInterval=100;
  var setFps = function(v){lastActionTime=Date.now();document.getElementById('fv').textContent=v;pvInterval=Math.round(1000/v);fetch('/api/fps?v='+v);if(pvTimer){clearInterval(pvTimer);pvTimer=setInterval(()=>{AT[editMode]();renderPv();},pvInterval);}}
  var setAuto = function(v){lastActionTime=Date.now();document.getElementById('bauto').classList.toggle('on',v);document.getElementById('bsingle').classList.toggle('on',!v);fetch('/api/autoplay?v='+(v?1:0));}
  var toggleRepeat = function(){lastActionTime=Date.now();const b=document.getElementById('brep');fetch('/api/repeat?v='+(b.classList.toggle('on')?1:0));}
  var playNow = function(){lastActionTime=Date.now();fetch('/api/play?mode='+parseInt(sel.value));}
  var showNumbers = function(){
  lastActionTime=Date.now();fetch('/api/shownum');
  showingNums=true;buildPanels();
  const b=document.getElementById('snb');
  b.innerHTML='<i data-lucide="loader" style="width:14px;height:14px"></i> 표시 중...';b.style.opacity='0.6';lucide.createIcons();
  setTimeout(()=>{showingNums=false;b.innerHTML='<i data-lucide="hash" style="width:14px;height:14px"></i> 번호 표시 (5초)';b.style.opacity='1';lucide.createIcons();buildPanels();},5000);
}

document.getElementById('editLabel').textContent='1. '+KR[0];
let lastPollHash='';
  var poll = function(){
  if(Date.now()-lastActionTime<3000)return;
  fetch('/api/status').then(r=>r.json()).then(d=>{
    document.getElementById('ip').textContent=d.ip;
    document.getElementById('ssid').textContent=d.ssid;
    document.getElementById('rssi').textContent=d.rssi+' dBm';
    document.getElementById('br').value=d.brightness;
    document.getElementById('bv').textContent=d.brightness;
    document.getElementById('dur').value=d.duration/1000;
    document.getElementById('dv').textContent=(d.duration/1000)+'s';
    document.getElementById('bauto').classList.toggle('on',d.autoPlay);
    document.getElementById('bsingle').classList.toggle('on',!d.autoPlay);
    document.getElementById('brep').classList.toggle('on',d.repeatMode);
    document.getElementById('ca').textContent=(d.mode+1)+'. '+KR[d.mode]+' / '+EN[d.mode];
    if(d.fps){document.getElementById('fpr').value=d.fps;document.getElementById('fv').textContent=d.fps;}
    if(d.panelOrders){const h=JSON.stringify(d.panelOrders)+JSON.stringify(d.panelFlips);if(h!==lastPollHash){lastPollHash=h;allOrders=d.panelOrders;allFlips=d.panelFlips;if(!showingNums)buildPanels();}}
  }).catch(()=>{});
}
poll();setInterval(poll,3000);
// ── Canvas Preview ──────────────────────────────────
let pb=Array.from({length:8},()=>new Uint8Array(32));
let pst={},pvTimer=null;
  var clrPb = function(){pb=Array.from({length:8},()=>new Uint8Array(32));}
  var sp = function(y,x,v){if(x>=0&&x<32&&y>=0&&y<8)pb[y][x]=v?1:0;}
  var renderPv = function(){
  const cv=document.getElementById('pv'),ctx=cv.getContext('2d'),S=12,R=5;
  ctx.fillStyle='#111';ctx.fillRect(0,0,384,96);
  for(let y=0;y<8;y++)for(let x=0;x<32;x++){
    ctx.beginPath();ctx.arc((31-x)*S+6,y*S+6,R,0,Math.PI*2);
    ctx.fillStyle=pb[y][x]?'#ff2222':'#1a0000';ctx.fill();
  }
}
const AT=[
// 0 Matrix Rain
  function(){const s=pst;if(!s.col)s.col=new Int32Array(32);for(let i=0;i<32;i++){if(Math.random()*100>90&&s.col[i]==0)s.col[i]=1;if(s.col[i]>0){sp(s.col[i]-1,i,0);if(s.col[i]<8){sp(s.col[i],i,1);s.col[i]++;}else s.col[i]=0;}}},
// 1 Firework
  function(){const s=pst;if(s.st==null)s.st=0;if(s.st==0){s.fx=4+Math.floor(Math.random()*24);s.fy=7;s.st=1;}else if(s.st==1){sp(s.fy,s.fx,0);s.fy--;sp(s.fy,s.fx,1);if(s.fy<3){s.st=2;s.fr=0;}}else{clrPb();for(let i=0;i<360;i+=45){let px=Math.round(s.fx+Math.cos(i*Math.PI/180)*s.fr),py=Math.round(s.fy+Math.sin(i*Math.PI/180)*s.fr);sp(py,px,1);}s.fr++;if(s.fr>5){s.st=0;clrPb();}}},
// 2 Spiral
  function(){const s=pst;if(s.step==null){s.step=0;s.sx=0;s.sy=0;s.dx=1;s.dy=0;s.xn=0;s.xx=31;s.yn=0;s.yx=7;clrPb();}sp(s.sy,s.sx,1);if(s.dx==1&&s.sx==s.xx){s.dx=0;s.dy=1;s.xx--;}else if(s.dy==1&&s.sy==s.yx){s.dy=0;s.dx=-1;s.yx--;}else if(s.dx==-1&&s.sx==s.xn){s.dx=0;s.dy=-1;s.xn++;}else if(s.dy==-1&&s.sy==s.yn){s.dy=0;s.dx=1;s.yn++;}s.sx+=s.dx;s.sy+=s.dy;s.step++;if(s.step>=256){s.step=0;s.sx=0;s.sy=0;s.dx=1;s.dy=0;s.xn=0;s.xx=31;s.yn=0;s.yx=7;clrPb();}},
// 3 Heart Pulse
  function(){const s=pst;if(s.grow==null)s.grow=true;clrPb();const hF=[0,0x1C,0x3E,0x7E,0x7E,0x3E,0x1C,0],hE=[0,0x1C,0x22,0x42,0x42,0x22,0x1C,0];for(let m=0;m<4;m++)for(let i=0;i<8;i++){let c=s.grow?hF[i]:hE[i];for(let y=0;y<8;y++)if((c>>y)&1)sp(y,m*8+i,1);}s.grow=!s.grow;},
// 4 Bouncing Ball
  function(){const s=pst;if(s.bx==null){s.bx=16;s.by=4;s.dx=0.8;s.dy=0.5;}sp(Math.round(s.by),Math.round(s.bx),0);s.bx+=s.dx;s.by+=s.dy;if(s.bx<=0||s.bx>=31)s.dx=-s.dx;if(s.by<=0||s.by>=7)s.dy=-s.dy;sp(Math.round(s.by),Math.round(s.bx),1);},
// 5 Starfield
  function(){const s=pst;if(!s.stars)s.stars=Array.from({length:10},()=>[Math.floor(Math.random()*32),Math.floor(Math.random()*8)]);clrPb();for(let i=0;i<10;i++){sp(s.stars[i][1],s.stars[i][0],1);s.stars[i][0]++;if(s.stars[i][0]>=32){s.stars[i][0]=0;s.stars[i][1]=Math.floor(Math.random()*8);}}},
// 6 Wave
  function(){const s=pst;if(s.off==null)s.off=0;clrPb();for(let x=0;x<32;x++)sp(Math.round(4+Math.sin(x*0.3+s.off)*3),x,1);s.off+=0.2;},
// 7 Knight Rider
  function(){const s=pst;if(s.kx==null){s.kx=0;s.kd=1;}clrPb();for(let i=-1;i<=1;i++){let cx=s.kx+i;if(cx>=0&&cx<32)for(let y=0;y<8;y++)sp(y,cx,1);}s.kx+=s.kd;if(s.kx<=0||s.kx>=31)s.kd=-s.kd;},
// 8 DNA Helix
  function(){const s=pst;if(s.off==null)s.off=0;clrPb();for(let x=0;x<32;x++){let y1=Math.round(4+Math.sin(x*0.4+s.off)*3),y2=Math.round(4+Math.sin(x*0.4+s.off+Math.PI)*3);sp(y1,x,1);sp(y2,x,1);if(Math.abs(y1-y2)<2)for(let y=Math.min(y1,y2);y<=Math.max(y1,y2);y++)sp(y,x,1);}s.off+=0.2;},
// 9 Rain
  function(){const s=pst;if(!s.buf)s.buf=Array.from({length:8},()=>new Uint8Array(32));for(let x=0;x<31;x++)for(let y=0;y<8;y++)s.buf[y][x]=s.buf[y][x+1];for(let y=0;y<8;y++)s.buf[y][31]=(Math.random()*100>95)?1:0;clrPb();for(let x=0;x<32;x++)for(let y=0;y<8;y++)if(s.buf[y][x])sp(y,x,1);},
// 10 Snake
  function(){const L=8,s=pst;if(!s.sx){s.sx=Array.from({length:L},(_,i)=>31-i);s.sy=new Array(L).fill(3);s.sd=0;}let hx=s.sx[L-1],hy=s.sy[L-1];if(Math.random()*10>8)s.sd=(s.sd+(Math.random()<0.5?1:3))%4;let nx=hx+(s.sd==0?1:s.sd==2?-1:0),ny=hy+(s.sd==1?1:s.sd==3?-1:0);if(nx<0||nx>=32||ny<0||ny>=8){s.sd=(s.sd+2)%4;nx=hx+(s.sd==0?1:s.sd==2?-1:0);ny=hy+(s.sd==1?1:s.sd==3?-1:0);}for(let i=0;i<L-1;i++){s.sx[i]=s.sx[i+1];s.sy[i]=s.sy[i+1];}s.sx[L-1]=Math.max(0,Math.min(31,nx));s.sy[L-1]=Math.max(0,Math.min(7,ny));clrPb();for(let i=0;i<L;i++)sp(s.sy[i],s.sx[i],1);},
// 11 Expanding Box
  function(){const s=pst;if(s.r==null)s.r=0;clrPb();for(let m=0;m<4;m++){let cx=m*8+4,cy=4;for(let x=cx-s.r;x<=cx+s.r;x++){sp(cy-s.r,x,1);sp(cy+s.r,x,1);}for(let y=cy-s.r;y<=cy+s.r;y++){sp(y,cx-s.r,1);sp(y,cx+s.r,1);}}s.r=(s.r+1)%5;},
// 12 Random Fill
  function(){const s=pst;if(s.cnt==null){s.cnt=0;clrPb();}if(s.cnt==0)clrPb();sp(Math.floor(Math.random()*8),Math.floor(Math.random()*32),1);s.cnt++;if(s.cnt>100)s.cnt=0;},
// 13 Radar Scan
  function(){const s=pst;if(s.ang==null)s.ang=0;clrPb();const rad=s.ang*Math.PI/180;for(let m=0;m<4;m++){let cx=m*8+4,cy=4;for(let r=0;r<6;r++)sp(Math.round(cy+Math.sin(rad)*r),Math.round(cx+Math.cos(rad)*r),1);}s.ang=(s.ang+10)%360;},
// 14 Clock Sweep
  function(){const s=pst;if(s.ang==null)s.ang=0;clrPb();const rad=s.ang*Math.PI/180;for(let r=0;r<15;r++)sp(Math.round(4+Math.sin(rad)*r),Math.round(16+Math.cos(rad)*r),1);s.ang=(s.ang+5)%360;},
// 15 Zig Zag
  function(){const s=pst;if(s.zx==null){s.zx=31;s.zy=0;s.zd=1;clrPb();}sp(s.zy,s.zx,1);s.zy+=s.zd;if(s.zy<0||s.zy>7){s.zd=-s.zd;s.zy+=s.zd;s.zx--;}if(s.zx<0){s.zx=31;clrPb();}},
// 16 Tetris
  function(){const s=pst;if(s.tx==null){s.tx=15;s.ty=0;}sp(s.ty,s.tx,0);sp(s.ty,s.tx+1,0);s.ty++;if(s.ty>7){s.ty=0;s.tx=Math.floor(Math.random()*30);}sp(s.ty,s.tx,1);sp(s.ty,s.tx+1,1);},
// 17 Loading Bar
  function(){const s=pst;if(s.lp==null)s.lp=0;clrPb();for(let x=0;x<=s.lp;x++)for(let y=2;y<6;y++)sp(y,x,1);s.lp++;if(s.lp>=32)s.lp=0;},
// 18 Heartbeat
  function(){const s=pst;if(s.hx==null){s.hx=0;s.ly=4;clrPb();}let y=4;if(s.hx%10==0)y=1;else if(s.hx%10==1)y=7;if(s.hx>0)sp(s.ly,s.hx-1,1);sp(y,s.hx,1);s.ly=y;s.hx++;if(s.hx>=32){s.hx=0;clrPb();}},
// 19 Rotating Bar
  function(){const s=pst;if(s.rb==null)s.rb=0;clrPb();for(let m=0;m<4;m++){let cx=m*8+4;if(s.rb==0)for(let i=2;i<6;i++)sp(i,cx,1);else if(s.rb==1)for(let i=-2;i<2;i++)sp(4+i,cx+i,1);else if(s.rb==2)for(let i=cx-2;i<cx+2;i++)sp(4,i,1);else for(let i=-2;i<2;i++)sp(4-i,cx+i,1);}s.rb=(s.rb+1)%4;},
// 20 Noise
  function(){for(let i=0;i<20;i++)sp(Math.floor(Math.random()*8),Math.floor(Math.random()*32),Math.random()>0.5?1:0);},
// 21 Curtain
  function(){const s=pst;if(s.cw==null){s.cw=0;s.cd=1;}clrPb();for(let i=0;i<s.cw;i++)for(let y=0;y<8;y++){sp(y,16+i,1);sp(y,15-i,1);}s.cw+=s.cd;if(s.cw>=16||s.cw<=0)s.cd=-s.cd;},
// 22 Warp Drive
  function(){const s=pst;if(!s.wr){s.wr=new Array(10).fill(0);s.wa=new Array(10).fill(0);}clrPb();for(let i=0;i<10;i++){if(s.wr[i]==0){s.wr[i]=1;s.wa[i]=Math.random()*Math.PI*2;}sp(Math.round(4+Math.sin(s.wa[i])*s.wr[i]),Math.round(16+Math.cos(s.wa[i])*s.wr[i]),1);s.wr[i]+=1.5;if(s.wr[i]>20)s.wr[i]=0;}},
// 23 Pacman
  function(){const s=pst;if(s.px==null)s.px=0;clrPb();for(let i=0;i<32;i+=4)sp(4,i,1);const mo=(s.px%2==0)?0x5A:0x7E,bo=0x3C;for(let y=0;y<8;y++){if((bo>>y)&1)sp(y,s.px,1);if((mo>>y)&1)sp(y,s.px+1,1);}s.px++;if(s.px>30)s.px=0;},
// 24 Growing Tree
  function(){const s=pst;if(s.th==null){s.th=0;clrPb();}if(s.th==0)clrPb();sp(7-s.th,16,1);if(s.th>3){sp(7-s.th,16-(s.th-3),1);sp(7-s.th,16+(s.th-3),1);}s.th++;if(s.th>7)s.th=0;},
// 25 Sand Fall
  function(){const s=pst;if(!s.fl)s.fl=new Uint8Array(32);const x=Math.floor(Math.random()*32);if(s.fl[x]<8){s.fl[x]++;for(let i=0;i<s.fl[x];i++)sp(7-i,x,1);}else{s.fl=new Uint8Array(32);clrPb();}},
// 26 Diagonal Move
  function(){const s=pst;if(s.off==null)s.off=0;clrPb();for(let x=0;x<32;x++)sp((x+s.off)%8,x,1);s.off++;},
// 27 Cross Move
  function(){const s=pst;if(s.cx==null){s.cx=31;s.cy=0;}clrPb();for(let i=0;i<32;i++)sp(s.cy,i,1);for(let i=0;i<8;i++)sp(i,s.cx,1);s.cx--;if(s.cx<0)s.cx=31;s.cy=(s.cy+1)%8;},
// 28 Ripple
  function(){const s=pst;if(s.rr==null)s.rr=0;clrPb();for(let i=0;i<360;i+=20)sp(Math.round(4+Math.sin(i*Math.PI/180)*s.rr),Math.round(16+Math.cos(i*Math.PI/180)*s.rr),1);s.rr=(s.rr+1)%10;},
// 29 Sparkle
  function(){clrPb();for(let x=0;x<32;x++){let v=Math.floor(Math.random()*256);for(let y=0;y<8;y++)if((v>>y)&1)sp(y,x,1);}}
];
  var startPv = function(m){
  if(pvTimer)clearInterval(pvTimer);
  pst={};clrPb();
  pvTimer=setInterval(()=>{AT[m]();renderPv();},pvInterval);
}
startPv(0);
</script></body></html>
)rawliteral";

// ── Web API handlers ──────────────────────────────
void handleRoot() { server.send_P(200, "text/html", INDEX_HTML); }

void handleStatus() {
  String j = "{";
  j += "\"mode\":"        + String(currentMode);
  j += ",\"autoPlay\":"   + String(autoPlay ? "true" : "false");
  j += ",\"repeatMode\":" + String(repeatMode ? "true" : "false");
  j += ",\"brightness\":" + String(brightness);
  j += ",\"duration\":"   + String(modeDuration);
  j += ",\"fps\":"        + String(1000 / frameInterval);
  j += ",\"ssid\":\""     + String(ssid) + "\"";
  j += ",\"ip\":\""       + WiFi.localIP().toString() + "\"";
  j += ",\"rssi\":"       + String(WiFi.RSSI());
  j += ",\"panelOrders\":[";
  for (int m = 0; m < NUM_MODES; m++) {
    if (m > 0) j += ",";
    j += "[" + String(panelOrders[m][0]) + "," + String(panelOrders[m][1]) + ","
             + String(panelOrders[m][2]) + "," + String(panelOrders[m][3]) + "]";
  }
  j += "]";
  j += ",\"panelFlips\":[";
  for (int m = 0; m < NUM_MODES; m++) {
    if (m > 0) j += ",";
    j += "[" + String(panelFlips[m][0]?"true":"false") + "," + String(panelFlips[m][1]?"true":"false") + ","
             + String(panelFlips[m][2]?"true":"false") + "," + String(panelFlips[m][3]?"true":"false") + "]";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleBrightness() {
  if (server.hasArg("v")) {
    brightness = constrain(server.arg("v").toInt(), 0, 15);
    mx.control(MD_MAX72XX::INTENSITY, brightness);
  }
  server.send(200, "text/plain", "ok");
}

void handleDuration() {
  if (server.hasArg("v"))
    modeDuration = (uint32_t)constrain(server.arg("v").toInt(), 1, 60) * 1000;
  server.send(200, "text/plain", "ok");
}

void handlePlay() {
  if (server.hasArg("mode")) {
    currentMode   = constrain(server.arg("mode").toInt(), 0, NUM_MODES - 1);
    modeStartTime = millis();
    aniGen++;   // force animation to restart from frame 0
    mx.clear();
  }
  server.send(200, "text/plain", "ok");
}

void handleAutoPlay() {
  if (server.hasArg("v")) autoPlay = server.arg("v") == "1";
  server.send(200, "text/plain", "ok");
}

void handleRepeat() {
  if (server.hasArg("v")) repeatMode = server.arg("v") == "1";
  server.send(200, "text/plain", "ok");
}

// Draw 1,2,3,4 on each visual panel slot (uses sPoint → respects panel order)
void drawPanelNumbers() {
  // 5-col × 7-row font bitmaps (column-major: bit6=top row, bit0=bottom row)
  static const uint8_t FONT[4][5] = {
    {0x00, 0x21, 0x7F, 0x01, 0x00}, // 1
    {0x21, 0x43, 0x45, 0x49, 0x61}, // 2
    {0x22, 0x41, 0x49, 0x49, 0x77}, // 3
    {0x08, 0x18, 0x28, 0x7F, 0x08}  // 4
  };
  mx.clear();
  for (int vis = 0; vis < 4; vis++) {
    int ox = vis * 8 + 1; // center 5-col digit in 8-col panel (1px left margin)
    for (int c = 0; c < 5; c++) {
      uint8_t col = FONT[3 - vis][c];  // [3-vis]=digit index, [c]=column bit
      for (int r = 0; r < 7; r++) {
        if (col & (1 << (6 - r))) sPointRaw(r, ox + c, true);
      }
    }
  }
  mx.update();
}

void handleShowNum() {
  showNumMode  = true;
  showNumStart = millis();
  drawPanelNumbers();
  server.send(200, "text/plain", "ok");
}

void handleFPS() {
  if (server.hasArg("v")) {
    int fps = constrain(server.arg("v").toInt(), 1, 60);
    frameInterval = 1000 / fps;
  }
  server.send(200, "text/plain", "ok");
}

void handlePanels() {
  int mode = server.hasArg("mode") ? constrain(server.arg("mode").toInt(), 0, NUM_MODES-1) : currentMode;
  if (server.hasArg("o")) {
    String o = server.arg("o");
    char buf[20]; o.toCharArray(buf, sizeof(buf));
    int i = 0; char* t = strtok(buf, ",");
    while (t && i < 4) { panelOrders[mode][i++] = atoi(t); t = strtok(NULL, ","); }
  }
  if (server.hasArg("f")) {
    String f = server.arg("f");
    char buf[20]; f.toCharArray(buf, sizeof(buf));
    int i = 0; char* t = strtok(buf, ",");
    while (t && i < 4) { panelFlips[mode][i++] = (atoi(t) == 1); t = strtok(NULL, ","); }
  }
  server.send(200, "text/plain", "ok");
}

// ── Animation functions ───────────────────────────
// Each checks aniGen to restart from frame 0 when play is clicked.

// 1. Matrix Rain
void aniMatrixRain() {
  static uint8_t gen=255, col[32];
  if (gen != aniGen) { gen=aniGen; memset(col,0,sizeof(col)); }
  for (int i=0; i<32; i++) {
    if (random(100)>90 && col[i]==0) col[i]=1;
    if (col[i]>0) {
      sPoint(col[i]-1,i,false);
      if (col[i]<8){sPoint(col[i],i,true);col[i]++;} else col[i]=0;
    }
  }
}

// 2. Firework
void aniFirework() {
  static uint8_t gen=255; static int state=0,x,y,r;
  if (gen!=aniGen){gen=aniGen;state=0;mx.clear();}
  if (state==0){x=random(4,28);y=7;state=1;}
  else if(state==1){sPoint(y,x,false);y--;sPoint(y,x,true);if(y<3){state=2;r=0;}}
  else{mx.clear();for(int i=0;i<360;i+=45){int px=x+cos(i*PI/180)*r,py=y+sin(i*PI/180)*r;if(px>=0&&px<32&&py>=0&&py<8)sPoint(py,px,true);}r++;if(r>5){state=0;mx.clear();}}
}

// 3. Spiral (no flicker: keep lit pixels, just add next one each frame)
void aniSpiral() {
  static uint8_t gen=255; static int step=0;
  static int sx=0,sy=0,sdx=1,sdy=0,sxmin=0,sxmax=31,symin=0,symax=7;
  if (gen!=aniGen){
    gen=aniGen; step=0;
    sx=0;sy=0;sdx=1;sdy=0;sxmin=0;sxmax=31;symin=0;symax=7;
    mx.clear();
  }
  // Light the current pixel, then advance cursor
  sPoint(sy,sx,true);
  if(sdx==1&&sx==sxmax){sdx=0;sdy=1;sxmax--;}
  else if(sdy==1&&sy==symax){sdy=0;sdx=-1;symax--;}
  else if(sdx==-1&&sx==sxmin){sdx=0;sdy=-1;sxmin++;}
  else if(sdy==-1&&sy==symin){sdy=0;sdx=1;symin++;}
  sx+=sdx; sy+=sdy;
  step++;
  if(step>=32*8){
    step=0; sx=0;sy=0;sdx=1;sdy=0;sxmin=0;sxmax=31;symin=0;symax=7;
    mx.clear();
  }
}

// 4. Pulsing Heart
const uint8_t heartFull[]={0x00,0x1C,0x3E,0x7E,0x7E,0x3E,0x1C,0x00};
const uint8_t heartEmpty[]={0x00,0x1C,0x22,0x42,0x42,0x22,0x1C,0x00};
void aniHeartPulse() {
  static uint8_t gen=255; static bool grow=true;
  if (gen!=aniGen){gen=aniGen;grow=true;}
  mx.clear();
  for(int m=0;m<4;m++) for(int i=0;i<8;i++){
    uint8_t c = grow ? heartFull[i] : heartEmpty[i];
    for(int y=0;y<8;y++) if((c>>y)&1) sPoint(y,m*8+i,true);
  }
  grow=!grow;
}

// 5. Bouncing Ball
void aniBouncingBall() {
  static uint8_t gen=255; static float x=16,y=4,dx=0.8,dy=0.5;
  if(gen!=aniGen){gen=aniGen;x=16;y=4;dx=0.8;dy=0.5;}
  sPoint((int)y,(int)x,false); x+=dx; y+=dy;
  if(x<=0||x>=31)dx=-dx; if(y<=0||y>=7)dy=-dy;
  sPoint((int)y,(int)x,true);
}

// 6. Starfield
void aniStarfield() {
  static uint8_t gen=255; static int stars[10][2]; static bool init=false;
  if(gen!=aniGen){gen=aniGen;init=false;}
  if(!init){for(int i=0;i<10;i++){stars[i][0]=random(32);stars[i][1]=random(8);}init=true;}
  mx.clear();
  for(int i=0;i<10;i++){
    sPoint(stars[i][1],stars[i][0],true); stars[i][0]++;
    if(stars[i][0]>=32){stars[i][0]=0;stars[i][1]=random(8);}
  }
}

// 7. Wave
void aniWave() {
  static uint8_t gen=255; static float off=0;
  if(gen!=aniGen){gen=aniGen;off=0;}
  mx.clear();
  for(int x=0;x<32;x++) sPoint(4+sin(x*0.3+off)*3,x,true);
  off+=0.2;
}

// 8. Knight Rider
void aniKnightRider() {
  static uint8_t gen=255; static int x=0,dir=1;
  if(gen!=aniGen){gen=aniGen;x=0;dir=1;}
  mx.clear();
  for(int i=-1;i<=1;i++){int cx=x+i;if(cx>=0&&cx<32)for(int y=0;y<8;y++)sPoint(y,cx,true);}
  x+=dir; if(x<=0||x>=31)dir=-dir;
}

// 9. DNA Helix
void aniDNA() {
  static uint8_t gen=255; static float off=0;
  if(gen!=aniGen){gen=aniGen;off=0;}
  mx.clear();
  for(int x=0;x<32;x++){
    int y1=4+sin(x*0.4+off)*3,y2=4+sin(x*0.4+off+PI)*3;
    sPoint(y1,x,true);sPoint(y2,x,true);
    if(abs(y1-y2)<2)for(int y=min(y1,y2);y<=max(y1,y2);y++)sPoint(y,x,true);
  }
  off+=0.2;
}

// 10. Rain
void aniRain() {
  static uint8_t gen=255; static bool buf[8][32]={};
  if(gen!=aniGen){gen=aniGen;memset(buf,0,sizeof(buf));}
  for(int x=0;x<31;x++) for(int y=0;y<8;y++) buf[y][x]=buf[y][x+1];
  for(int y=0;y<8;y++) buf[y][31]=(random(100)>95);
  mx.clear();
  for(int x=0;x<32;x++) for(int y=0;y<8;y++) if(buf[y][x])sPoint(y,x,true);
}

// 11. Snake
void aniSnake() {
  const int LEN=8;
  static uint8_t gen=255; static int sx[LEN],sy[LEN],dir=0; static bool init=false;
  if(gen!=aniGen){gen=aniGen;init=false;dir=0;}
  if(!init){for(int i=0;i<LEN;i++){sx[i]=31-i;sy[i]=3;}init=true;}
  int h=LEN-1,nx=sx[h],ny=sy[h];
  if(random(10)>8)dir=(dir+(random(2)?1:3))%4;
  if(dir==0)nx++;else if(dir==1)ny++;else if(dir==2)nx--;else ny--;
  if(nx<0||nx>=32||ny<0||ny>=8){dir=(dir+2)%4;nx=sx[h]+(dir==0?1:(dir==2?-1:0));ny=sy[h]+(dir==1?1:(dir==3?-1:0));}
  for(int i=0;i<LEN-1;i++){sx[i]=sx[i+1];sy[i]=sy[i+1];}
  sx[h]=constrain(nx,0,31);sy[h]=constrain(ny,0,7);
  mx.clear();for(int i=0;i<LEN;i++)sPoint(sy[i],sx[i],true);
}

// 12. Expanding Box
void aniExpandingBox() {
  static uint8_t gen=255; static int r=0;
  if(gen!=aniGen){gen=aniGen;r=0;}
  mx.clear();
  for(int m=0;m<4;m++){int cx=m*8+4,cy=4;
    for(int x=cx-r;x<=cx+r;x++){sPoint(cy-r,x,true);sPoint(cy+r,x,true);}
    for(int y=cy-r;y<=cy+r;y++){sPoint(y,cx-r,true);sPoint(y,cx+r,true);}
  }
  r=(r+1)%5;
}

// 13. Random Fill
void aniRandomFill() {
  static uint8_t gen=255; static int cnt=0;
  if(gen!=aniGen){gen=aniGen;cnt=0;mx.clear();}
  if(cnt==0)mx.clear();
  sPoint(random(8),random(32),true); cnt++; if(cnt>100)cnt=0;
}

// 14. Radar Scan
void aniRadar() {
  static uint8_t gen=255; static int angle=0;
  if(gen!=aniGen){gen=aniGen;angle=0;}
  mx.clear(); float rad=angle*PI/180;
  for(int m=0;m<4;m++){int cx=m*8+4,cy=4;
    for(int r=0;r<6;r++){int px=cx+cos(rad)*r,py=cy+sin(rad)*r;sPoint(py,px,true);}
  }
  angle=(angle+10)%360;
}

// 15. Clock Sweep
void aniClock() {
  static uint8_t gen=255; static int angle=0;
  if(gen!=aniGen){gen=aniGen;angle=0;}
  mx.clear(); float rad=angle*PI/180;
  for(int r=0;r<15;r++){int px=16+cos(rad)*r,py=4+sin(rad)*r;sPoint(py,px,true);}
  angle=(angle+5)%360;
}

// 16. Zig Zag
void aniZigZag() {
  static uint8_t gen=255; static int x=31,y=0,dy=1;
  if(gen!=aniGen){gen=aniGen;x=31;y=0;dy=1;mx.clear();}
  sPoint(y,x,true); y+=dy;
  if(y<0||y>7){dy=-dy;y+=dy;x--;}
  if(x<0){x=31;mx.clear();}
}

// 17. Tetris
void aniTetris() {
  static uint8_t gen=255; static int tx=15,ty=0;
  if(gen!=aniGen){gen=aniGen;tx=15;ty=0;}
  sPoint(ty,tx,false);sPoint(ty,tx+1,false); ty++;
  if(ty>7){ty=0;tx=random(30);}
  sPoint(ty,tx,true);sPoint(ty,tx+1,true);
}

// 18. Loading Bar (left → right)
void aniLoading() {
  static uint8_t gen=255; static int p=0;
  if(gen!=aniGen){gen=aniGen;p=0;}
  mx.clear();
  for(int x=0;x<=p;x++) for(int y=2;y<6;y++) sPoint(y,x,true);
  p++; if(p>=32)p=0;
}

// 19. Heartbeat Graph (left → right)
void aniHeartbeat() {
  static uint8_t gen=255; static int x=0,lastY=4;
  if(gen!=aniGen){gen=aniGen;x=0;lastY=4;mx.clear();}
  int y=4; if(x%10==0)y=1; else if(x%10==1)y=7;
  sPoint(lastY,x-1,true); sPoint(y,x,true); lastY=y;
  x++; if(x>=32){x=0;mx.clear();}
}

// 20. Rotating Bar
void aniRotatingBar() {
  static uint8_t gen=255; static int state=0;
  if(gen!=aniGen){gen=aniGen;state=0;}
  mx.clear();
  for(int m=0;m<4;m++){int cx=m*8+4;
    if(state==0)for(int i=2;i<6;i++)sPoint(i,cx,true);
    else if(state==1)for(int i=-2;i<2;i++)sPoint(4+i,cx+i,true);
    else if(state==2)for(int i=cx-2;i<cx+2;i++)sPoint(4,i,true);
    else for(int i=-2;i<2;i++)sPoint(4-i,cx+i,true);
  }
  state=(state+1)%4;
}

// 21. Noise
void aniNoise() { for(int i=0;i<20;i++)sPoint(random(8),random(32),random(2)); }

// 22. Curtain
void aniCurtain() {
  static uint8_t gen=255; static int w=0,dir=1;
  if(gen!=aniGen){gen=aniGen;w=0;dir=1;}
  mx.clear();
  for(int i=0;i<w;i++) for(int y=0;y<8;y++){sPoint(y,16+i,true);sPoint(y,15-i,true);}
  w+=dir; if(w>=16||w<=0)dir=-dir;
}

// 23. Warp Drive
void aniWarp() {
  static uint8_t gen=255; static float r[10],a[10];
  if(gen!=aniGen){gen=aniGen;memset(r,0,sizeof(r));}
  mx.clear();
  for(int i=0;i<10;i++){
    if(r[i]==0){r[i]=1;a[i]=random(360)*PI/180;}
    int px=16+cos(a[i])*r[i],py=4+sin(a[i])*r[i];
    sPoint(py,px,true); r[i]+=1.5; if(r[i]>20)r[i]=0;
  }
}

// 24. Pacman (left → right)
void aniPacman() {
  static uint8_t gen=255; static int x=0;
  if(gen!=aniGen){gen=aniGen;x=0;}
  mx.clear();
  for(int i=0;i<32;i+=4) sPoint(4,i,true);
  uint8_t mouth=(x%2==0)?0x5A:0x7E, body=0x3C;
  for(int y=0;y<8;y++){
    if((body>>y)&1)sPoint(y,x,true);
    if((mouth>>y)&1)sPoint(y,x+1,true);
  }
  x++; if(x>30)x=0;
}

// 25. Growing Tree
void aniTree() {
  static uint8_t gen=255; static int h=0;
  if(gen!=aniGen){gen=aniGen;h=0;mx.clear();}
  if(h==0)mx.clear();
  sPoint(7-h,16,true);
  if(h>3){sPoint(7-h,16-(h-3),true);sPoint(7-h,16+(h-3),true);}
  h++; if(h>7)h=0;
}

// 26. Sand Fall
void aniSand() {
  static uint8_t gen=255; static uint8_t fl[32]; static bool init=false;
  if(gen!=aniGen){gen=aniGen;init=false;}
  if(!init){memset(fl,0,32);init=true;}
  int x=random(32);
  if(fl[x]<8){
    for(int y=0;y<8-fl[x];y++){sPoint(y,x,true);delay(5);mx.update();sPoint(y,x,false);}
    fl[x]++; for(int i=0;i<fl[x];i++)sPoint(7-i,x,true);
  } else{memset(fl,0,32);mx.clear();}
}

// 27. Diagonal Move
void aniDiagonal() {
  static uint8_t gen=255; static int off=0;
  if(gen!=aniGen){gen=aniGen;off=0;}
  mx.clear();
  for(int x=0;x<32;x++) sPoint((x+off)%8,x,true);
  off++;
}

// 28. Cross Move
void aniCross() {
  static uint8_t gen=255; static int x=31,y=0;
  if(gen!=aniGen){gen=aniGen;x=31;y=0;}
  mx.clear();
  for(int i=0;i<32;i++) sPoint(y,i,true);
  for(int i=0;i<8;i++) sPoint(i,x,true);
  x--; if(x<0)x=31; y=(y+1)%8;
}

// 29. Ripple
void aniRipple() {
  static uint8_t gen=255; static int r=0;
  if(gen!=aniGen){gen=aniGen;r=0;}
  mx.clear();
  for(int i=0;i<360;i+=20){int px=16+cos(i*PI/180)*r,py=4+sin(i*PI/180)*r;sPoint(py,px,true);}
  r=(r+1)%10;
}

// 30. Sparkle
void aniSparkle() {
  mx.clear();
  for(int x=0;x<32;x++){uint8_t v=random(256);for(int y=0;y<8;y++)if((v>>y)&1)sPoint(y,x,true);}
}

// ── Setup ─────────────────────────────────────────
void setup() {
  Serial.begin(115200);



  oled.init();
  oled.flipScreenVertically();
  oled.clear();
  oled.setFont(ArialMT_Plain_10);
  oled.setTextAlignment(TEXT_ALIGN_CENTER);
  oled.drawString(64, 22, "Connecting WiFi...");
  oled.drawString(64, 36, ssid);
  oled.display();

  WiFi.begin(ssid, password);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries++ < 40) delay(500);

  if (WiFi.status() == WL_CONNECTED) {
    showingIP   = true;
    ipShowStart = millis();
    showIPOnOLED();
    Serial.println("IP: " + WiFi.localIP().toString());

    server.on("/",               handleRoot);
    server.on("/api/status",     handleStatus);
    server.on("/api/brightness", handleBrightness);
    server.on("/api/duration",   handleDuration);
    server.on("/api/play",       handlePlay);
    server.on("/api/autoplay",   handleAutoPlay);
    server.on("/api/repeat",     handleRepeat);
    server.on("/api/panels",     handlePanels);
    server.on("/api/fps",        handleFPS);
    server.on("/api/shownum",    handleShowNum);
    server.begin();
  } else {
    oled.clear();
    oled.setFont(ArialMT_Plain_10);
    oled.setTextAlignment(TEXT_ALIGN_CENTER);
    oled.drawString(64, 26, "WiFi Failed");
    oled.drawString(64, 40, "Offline Mode");
    oled.display();
    delay(2000);
  }

  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, brightness);
  mx.clear();
  modeStartTime = millis();
}

// ── Loop ──────────────────────────────────────────
void loop() {
  server.handleClient();

  if (showingIP && millis() - ipShowStart > IP_SHOW_MS) {
    showingIP = false;
    updateOLED(currentMode);
  }

  // Panel number display mode: freeze animation for SHOWNUM_MS
  if (showNumMode) {
    if (millis() - showNumStart > SHOWNUM_MS) {
      showNumMode = false;
      aniGen++;
      mx.clear();
      lastUpdate = millis();
    }
    return;
  }

  uint32_t now = millis();
  if (now - lastUpdate > frameInterval) {
    switch (currentMode) {
      case  0: aniMatrixRain();   break; case  1: aniFirework();     break;
      case  2: aniSpiral();       break; case  3: aniHeartPulse();   break;
      case  4: aniBouncingBall(); break; case  5: aniStarfield();    break;
      case  6: aniWave();         break; case  7: aniKnightRider();  break;
      case  8: aniDNA();          break; case  9: aniRain();          break;
      case 10: aniSnake();        break; case 11: aniExpandingBox(); break;
      case 12: aniRandomFill();   break; case 13: aniRadar();         break;
      case 14: aniClock();        break; case 15: aniZigZag();        break;
      case 16: aniTetris();       break; case 17: aniLoading();       break;
      case 18: aniHeartbeat();    break; case 19: aniRotatingBar();  break;
      case 20: aniNoise();        break; case 21: aniCurtain();       break;
      case 22: aniWarp();         break; case 23: aniPacman();        break;
      case 24: aniTree();         break; case 25: aniSand();          break;
      case 26: aniDiagonal();     break; case 27: aniCross();         break;
      case 28: aniRipple();       break; case 29: aniSparkle();       break;
    }
    mx.update();
    lastUpdate = now;
    if (!showingIP) updateOLED(currentMode);
  }

  if (!repeatMode && autoPlay && now - modeStartTime > modeDuration) {
    currentMode   = (currentMode + 1) % NUM_MODES;
    modeStartTime = now;
    aniGen++;   // reset new animation to frame 0
    mx.clear();
  }
}
