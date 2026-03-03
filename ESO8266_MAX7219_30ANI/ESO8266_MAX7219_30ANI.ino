/*
 * ESP8266 NodeMCU v2 + MAX7219 (8x8 x 4)
 * Pin Configuration:
 * - MAX7219: DIN=D7, CLK=D4, CS=D8
 * - OLED: SDA=D5, SCL=D6
 * 
 * 30 Cool Animations for 32x8 LED Matrix
 */

#include <MD_MAX72xx.h>
#include <Wire.h>
#include "SSD1306Wire.h"

// Hardware configuration
#define HARDWARE_TYPE MD_MAX72XX::ICSTATION_HW  // Switched back to ICSTATION_HW as requested
#define MAX_DEVICES 4
#define CLK_PIN   D4
#define DATA_PIN  D7
#define CS_PIN    D8

#define OLED_SDA  D5
#define OLED_SCL  D6

// Objects
MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
SSD1306Wire oled(0x3c, OLED_SDA, OLED_SCL);

// Timing and State
uint8_t currentMode = 0;
uint32_t lastUpdate = 0;
uint32_t modeStartTime = 0;
#define MODE_DURATION 10000 // Each animation for 10 seconds
#define NUM_MODES 30

// Animation names (Korean)
const char* modeNames[] = {
  "1. 매트릭스 레인",
  "2. 불꽃놀이",
  "3. 회오리 바람",
  "4. 두근거리는 하트",
  "5. 통통 튀는 공",
  "6. 밤하늘의 별",
  "7. 물결치는 파도",
  "8. 전격 Z작전",
  "9. DNA 나선",
  "10. 소나기",
  "11. 기어가는 뱀",
  "12. 커지는 사각형",
  "13. 랜덤 채우기",
  "14. 레이더 스캔",
  "15. 시계 바늘",
  "16. 지그재그",
  "17. 테트리스 블록",
  "18. 로딩 바",
  "19. 심박수 그래프",
  "20. 회전하는 막대",
  "21. 랜덤 노이즈",
  "22. 커튼 열기",
  "23. 워프 드라이브",
  "24. 팩맨",
  "25. 자라나는 나무",
  "26. 모래시계",
  "27. 사선 이동",
  "28. 십자 이동",
  "29. 원형 파동",
  "30. 마지막 축제"
};

const char* modeNamesEng[] = {
  "Matrix Rain", "Firework", "Spiral", "Heart Pulse", "Bouncing Ball",
  "Starfield", "Wave", "Knight Rider", "DNA Helix", "Rain",
  "Snake", "Expanding Box", "Random Fill", "Radar Scan", "Clock Sweep",
  "Zig Zag", "Tetris", "Loading Bar", "Heartbeat", "Rotating Bar",
  "Noise", "Curtain", "Warp Drive", "Pacman", "Growing Tree",
  "Sand Fall", "Diagonal Move", "Cross Move", "Ripple", "Sparkle"
};

// --- Helper Functions ---
void updateOLED(int modeIdx) {
  uint32_t elapsed = (millis() - modeStartTime) / 1000;
  uint32_t total = MODE_DURATION / 1000;
  if (elapsed > total) elapsed = total;

  oled.clear();
  
  // Upper Bar: Mode Index
  oled.setFont(ArialMT_Plain_10);
  oled.setTextAlignment(TEXT_ALIGN_LEFT);
  oled.drawString(0, 0, "Animation");
  
  oled.setTextAlignment(TEXT_ALIGN_RIGHT);
  char modeBuf[20];
  sprintf(modeBuf, "[ %02d / %02d ]", modeIdx + 1, NUM_MODES);
  oled.drawString(128, 0, modeBuf);
  
  oled.drawHorizontalLine(0, 15, 128);
  
  // Main Center: English Title (for font support)
  oled.setFont(ArialMT_Plain_16);
  oled.setTextAlignment(TEXT_ALIGN_CENTER);
  oled.drawString(64, 20, modeNamesEng[modeIdx]);
  
  // Progress Section
  oled.drawProgressBar(14, 44, 100, 7, (elapsed * 100) / total);
  
  oled.setFont(ArialMT_Plain_10);
  String timeInfo = "Progress: " + String(elapsed) + "s / " + String(total) + "s";
  oled.drawString(64, 53, timeInfo);
  
  oled.display();
}

// --- Animation Functions ---

// 1. Matrix Rain
void aniMatrixRain() {
  static uint8_t columns[32];
  for (int i = 0; i < 32; i++) {
    if (random(100) > 90 && columns[i] == 0) columns[i] = 1;
    if (columns[i] > 0) {
      mx.setPoint(columns[i]-1, i, false);
      if (columns[i] < 8) {
        mx.setPoint(columns[i], i, true);
        columns[i]++;
      } else {
        columns[i] = 0;
      }
    }
  }
}

// 2. Firework
void aniFirework() {
  static int state = 0;
  static int x, y, r;
  if (state == 0) {
    x = random(4, 28); y = 7; state = 1;
  } else if (state == 1) {
    mx.setPoint(y, x, false);
    y--;
    mx.setPoint(y, x, true);
    if (y < 3) { state = 2; r = 0; }
  } else if (state == 2) {
    mx.clear();
    for (int i=0; i<360; i+=45) {
      int px = x + cos(i*PI/180)*r;
      int py = y + sin(i*PI/180)*r;
      if (px>=0 && px<32 && py>=0 && py<8) mx.setPoint(py, px, true);
    }
    r++;
    if (r > 5) { state = 0; mx.clear(); }
  }
}

// 3. Spiral
void aniSpiral() {
  static int step = 0;
  int xmin = 0, xmax = 31, ymin = 0, ymax = 7;
  mx.clear();
  int x = 0, y = 0, dx = 1, dy = 0;
  for (int i = 0; i <= step; i++) {
    mx.setPoint(y, x, true);
    if (dx == 1 && x == xmax) { dx = 0; dy = 1; xmax--; }
    else if (dy == 1 && y == ymax) { dy = 0; dx = -1; ymax--; }
    else if (dx == -1 && x == xmin) { dx = 0; dy = -1; xmin++; }
    else if (dy == -1 && y == ymin) { dy = 0; dx = 1; ymin++; }
    x += dx; y += dy;
  }
  step = (step + 1) % (32 * 8);
}

// 4. Pulsing Heart
const uint8_t heart[] = {0x00, 0x1C, 0x3E, 0x7E, 0x7E, 0x3E, 0x1C, 0x00}; // Corrected horizontal heart pattern
void aniHeartPulse() {
  static bool grow = true;
  mx.clear();
  for (int m=0; m<4; m++) {
    for (int i=0; i<8; i++) {
        uint8_t colData = heart[i];
        if (!grow) colData &= 0x36; // Simple masking for pulsing effect
        mx.setColumn(m*8 + i, colData); // Draw relative to each panel's start column
    }
  }
  grow = !grow;
}

// 5. Bouncing Ball
void aniBouncingBall() {
  static float x = 16, y = 4, dx = 0.8, dy = 0.5;
  mx.setPoint((int)y, (int)x, false);
  x += dx; y += dy;
  if (x <= 0 || x >= 31) dx = -dx;
  if (y <= 0 || y >= 7) dy = -dy;
  mx.setPoint((int)y, (int)x, true);
}

// 6. Starfield
void aniStarfield() {
  static int stars[10][2];
  static bool init = false;
  if (!init) { for(int i=0; i<10; i++) { stars[i][0] = random(32); stars[i][1] = random(8); } init = true; }
  mx.clear();
  for (int i=0; i<10; i++) {
    mx.setPoint(stars[i][1], stars[i][0], true);
    stars[i][0]--;
    if (stars[i][0] < 0) { stars[i][0] = 31; stars[i][1] = random(8); }
  }
}

// 7. Wave
void aniWave() {
  static float offset = 0;
  mx.clear();
  for (int x=0; x<32; x++) {
    int y = 4 + sin(x*0.3 + offset)*3;
    mx.setPoint(y, x, true);
  }
  offset += 0.2;
}

// 8. Knight Rider
void aniKnightRider() {
  static int x = 0, dir = 1;
  mx.clear();
  for(int i=-1; i<=1; i++) {
    if (x+i >=0 && x+i < 32) {
      for(int y=0; y<8; y++) mx.setPoint(y, x+i, true);
    }
  }
  x += dir;
  if (x <= 0 || x >= 31) dir = -dir;
}

// 9. DNA Helix
void aniDNA() {
  static float offset = 0;
  mx.clear();
  for (int x=0; x<32; x++) {
    int y1 = 4 + sin(x*0.4 + offset)*3;
    int y2 = 4 + sin(x*0.4 + offset + PI)*3;
    mx.setPoint(y1, x, true);
    mx.setPoint(y2, x, true);
    if (abs(y1-y2) < 2) {
       for(int y=min(y1,y2); y<=max(y1,y2); y++) mx.setPoint(y,x,true);
    }
  }
  offset += 0.2;
}

// 10. Rain
void aniRain() {
  mx.transform(MD_MAX72XX::TSL);
  for (int y=0; y<8; y++) {
    if (random(100) > 95) mx.setPoint(y, 31, true);
    else mx.setPoint(y, 31, false);
  }
}

// 11. Snake
void aniSnake() {
  static int sx[10], sy[10];
  static int dir = 0; 
  static bool init = false;
  if (!init) { for(int i=0; i<10; i++) { sx[i]=i; sy[i]=4; } init=true; }
  mx.setPoint(sy[0], sx[0], false);
  for(int i=0; i<9; i++) { sx[i]=sx[i+1]; sy[i]=sy[i+1]; }
  if (random(10) > 8) dir = (dir + (random(2)?1:3)) % 4;
  int nx = sx[9] + (dir==0?1:(dir==2?-1:0));
  int ny = sy[9] + (dir==1?1:(dir==3?-1:0));
  if (nx<0 || nx>31 || ny<0 || ny>7) dir = (dir+2)%4;
  sx[9] += (dir==0?1:(dir==2?-1:0));
  sy[9] += (dir==1?1:(dir==3?-1:0));
  sx[9] = constrain(sx[9], 0, 31);
  sy[9] = constrain(sy[9], 0, 7);
  for(int i=0; i<10; i++) mx.setPoint(sy[i], sx[i], true);
}

// 12. Expanding Box
void aniExpandingBox() {
  static int r = 0;
  mx.clear();
  for (int m=0; m<4; m++) {
    int cx = m*8 + 4; int cy = 4;
    for(int x=cx-r; x<=cx+r; x++) { mx.setPoint(cy-r, x, true); mx.setPoint(cy+r, x, true); }
    for(int y=cy-r; y<=cy+r; y++) { mx.setPoint(y, cx-r, true); mx.setPoint(y, cx+r, true); }
  }
  r = (r + 1) % 5;
}

// 13. Random Fill
void aniRandomFill() {
  static int cnt = 0;
  if (cnt == 0) mx.clear();
  mx.setPoint(random(8), random(32), true);
  cnt++;
  if (cnt > 100) cnt = 0;
}

// 14. Radar Scan
void aniRadar() {
  static int angle = 0;
  mx.clear();
  float rad = angle * PI / 180;
  for (int m=0; m<4; m++) {
    int cx = m*8 + 4; int cy = 4;
    for(int r=0; r<6; r++) {
      int px = cx + cos(rad)*r; int py = cy + sin(rad)*r;
      mx.setPoint(py, px, true);
    }
  }
  angle = (angle + 10) % 360;
}

// 15. Clock Sweep
void aniClock() {
  static int angle = 0;
  mx.clear();
  float rad = angle * PI / 180;
  for(int r=0; r<15; r++) {
    int px = 16 + cos(rad)*r; int py = 4 + sin(rad)*r;
    mx.setPoint(py, px, true);
  }
  angle = (angle + 5) % 360;
}

// 16. Zig Zag
void aniZigZag() {
  static int x = 0, y = 0, dy = 1;
  mx.setPoint(y, x, true);
  y += dy;
  if (y < 0 || y > 7) { dy = -dy; y += dy; x++; }
  if (x >= 32) { x = 0; mx.clear(); }
}

// 17. Tetris
void aniTetris() {
  static int tx = 15, ty = 0;
  mx.setPoint(ty, tx, false); mx.setPoint(ty, tx+1, false);
  ty++;
  if (ty > 7) { ty = 0; tx = random(30); }
  mx.setPoint(ty, tx, true); mx.setPoint(ty, tx+1, true);
}

// 18. Loading Bar
void aniLoading() {
  static int p = 0;
  mx.clear();
  for(int i=0; i<p; i++) mx.setColumn(i, 0x3C);
  p = (p + 1) % 33;
}

// 19. Heartbeat Graph
void aniHeartbeat() {
  static int x = 0; static int lastY = 4;
  int y = 4;
  if (x % 10 == 0) y = 1; else if (x % 10 == 1) y = 7;
  mx.setPoint(lastY, x-1, true); mx.setPoint(y, x, true);
  lastY = y; x++;
  if (x >= 32) { x = 0; mx.clear(); }
}

// 20. Rotating Bar
void aniRotatingBar() {
  static int state = 0;
  mx.clear();
  for (int m=0; m<4; m++) {
    int cx = m*8+4;
    if (state == 0) for(int i=2; i<6; i++) mx.setPoint(i, cx, true);
    else if (state == 1) for(int i=-2; i<2; i++) mx.setPoint(4+i, cx+i, true);
    else if (state == 2) { for(int i=cx-2; i<cx+2; i++) mx.setPoint(4, i, true); }
    else if (state == 3) for(int i=-2; i<2; i++) mx.setPoint(4-i, cx+i, true);
  }
  state = (state + 1) % 4;
}

// 21. Noise
void aniNoise() {
  for(int i=0; i<20; i++) mx.setPoint(random(8), random(32), random(2));
}

// 22. Curtain
void aniCurtain() {
  static int w = 0, dir = 1;
  mx.clear();
  for(int i=0; i<w; i++) { mx.setColumn(16+i, 0xFF); mx.setColumn(15-i, 0xFF); }
  w += dir;
  if (w >= 16 || w <= 0) dir = -dir;
}

// 23. Warp Drive
void aniWarp() {
  mx.clear();
  static float r[10]; static float a[10];
  for(int i=0; i<10; i++) {
    if (r[i] == 0) { r[i]=1; a[i]=random(360)*PI/180; }
    int px = 16 + cos(a[i])*r[i]; int py = 4 + sin(a[i])*r[i];
    mx.setPoint(py, px, true); r[i] += 1.5;
    if (r[i] > 20) r[i] = 0;
  }
}

// 24. Pacman
void aniPacman() {
  static int x = 0;
  mx.clear();
  for(int i=0; i<32; i+=4) mx.setPoint(4, i, true);
  mx.setPoint(4, x, false); mx.setColumn(x, 0x3C); mx.setColumn(x+1, (x%2)?0x7E:0x5A);
  x++; if (x > 31) x = 0;
}

// 25. Growing Tree
void aniTree() {
  static int h = 0;
  if (h == 0) mx.clear();
  mx.setPoint(7-h, 16, true);
  if (h > 3) { mx.setPoint(7-h, 16-(h-3), true); mx.setPoint(7-h, 16+(h-3), true); }
  h++; if (h > 7) h = 0;
}

// 26. Sand Fall
void aniSand() {
  static uint8_t floor[32]; static bool init = false;
  if (!init) { memset(floor, 0, 32); init=true; }
  int x = random(32);
  if (floor[x] < 8) {
    for(int y=0; y<8-floor[x]; y++) {
      mx.setPoint(y, x, true); delay(5); mx.update(); mx.setPoint(y, x, false);
    }
    floor[x]++; for(int i=0; i<floor[x]; i++) mx.setPoint(7-i, x, true);
  } else {
    memset(floor, 0, 32); mx.clear();
  }
}

// 27. Diagonal Move
void aniDiagonal() {
  static int offset = 0;
  mx.clear();
  for(int x=0; x<32; x++) mx.setPoint((x+offset)%8, x, true);
  offset++;
}

// 28. Cross Move
void aniCross() {
  static int x = 0, y = 0;
  mx.clear();
  for(int i=0; i<32; i++) mx.setPoint(y, i, true);
  for(int i=0; i<8; i++) mx.setPoint(i, x, true);
  x = (x+1)%32; y = (y+1)%8;
}

// 29. Ripple
void aniRipple() {
  static int r = 0;
  mx.clear();
  for(int i=0; i<360; i+=20) {
    int px = 16 + cos(i*PI/180)*r; int py = 4 + sin(i*PI/180)*r;
    mx.setPoint(py, px, true);
  }
  r = (r+1)%10;
}

// 30. Sparkle
void aniSparkle() {
  for(int i=0; i<32; i++) mx.setColumn(i, random(256));
}

void setup() {
  Serial.begin(115200);
  oled.init();
  oled.flipScreenVertically();
  updateOLED(0);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 5);
  mx.clear();
  modeStartTime = millis();
}

void loop() {
  uint32_t now = millis();
  if (now - lastUpdate > 100) {
    switch(currentMode) {
      case 0: aniMatrixRain(); break; case 1: aniFirework(); break; case 2: aniSpiral(); break;
      case 3: aniHeartPulse(); break; case 4: aniBouncingBall(); break; case 5: aniStarfield(); break;
      case 6: aniWave(); break; case 7: aniKnightRider(); break; case 8: aniDNA(); break;
      case 9: aniRain(); break; case 10: aniSnake(); break; case 11: aniExpandingBox(); break;
      case 12: aniRandomFill(); break; case 13: aniRadar(); break; case 14: aniClock(); break;
      case 15: aniZigZag(); break; case 16: aniTetris(); break; case 17: aniLoading(); break;
      case 18: aniHeartbeat(); break; case 19: aniRotatingBar(); break; case 20: aniNoise(); break;
      case 21: aniCurtain(); break; case 22: aniWarp(); break; case 23: aniPacman(); break;
      case 24: aniTree(); break; case 25: aniSand(); break; case 26: aniDiagonal(); break;
      case 27: aniCross(); break; case 28: aniRipple(); break; case 29: aniSparkle(); break;
    }
    mx.update();
    lastUpdate = now;
    updateOLED(currentMode);
  }
  if (now - modeStartTime > MODE_DURATION) {
    currentMode = (currentMode + 1) % NUM_MODES;
    modeStartTime = now;
    mx.clear();
    updateOLED(currentMode);
  }
}
