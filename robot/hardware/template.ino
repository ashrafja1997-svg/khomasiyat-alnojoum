// ليبيا على شريحة ESP32: وجه على شاشة، ذراعان، صوت، وعقل عصبي داخل الشريحة بلا إنترنت.
// هذا الملف مولّد من hardware/build.js، فالتعديل الدائم يكون في template.ino و data.js
#include <Arduino.h>
#include <Wire.h>
#include <math.h>

const int SDA_PIN = 21, SCL_PIN = 22, LEFT_ARM = 18, RIGHT_ARM = 19, BUZZER = 25, BUTTON = 26;
const int OLED = 0x3C;

enum Mood { CALM, HAPPY, SAD, PUZZLED };
struct Topic { const char *id; const char *name; Mood mood; bool wave; const char *replies[3]; };

/*MODEL*/

uint32_t vocabHash[VOCAB];
int8_t W1[VOCAB * HIDDEN];
float neurons[HIDDEN], probs[TOPICS];
uint8_t screen[1024];

// ---------- العقل ----------
void decode64(const char *s, uint8_t *out, size_t size) {
  uint32_t bits = 0; int count = 0; size_t n = 0;
  for (; *s && *s != '=' && n < size; s++) {
    int v = *s >= 'a' ? *s - 'a' + 26 : *s >= 'A' ? *s - 'A' : *s >= '0' ? *s - '0' + 52 : *s == '+' ? 62 : 63;
    bits = (bits << 6) | v; count += 6;
    if (count >= 8) { count -= 8; out[n++] = (bits >> count) & 255; }
  }
}

uint32_t hashAdd(uint32_t h, uint16_t c) {  // FNV-1a
  h = (h ^ (c & 255)) * 16777619u;
  return (h ^ (c >> 8)) * 16777619u;
}

int findFeature(uint32_t h) {
  int lo = 0, hi = VOCAB - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (vocabHash[mid] == h) return mid;
    if (vocabHash[mid] < h) lo = mid + 1; else hi = mid - 1;
  }
  return -1;
}

// نفس توحيد الكتابة الموجود في brain.js. يرجع 0 للحركات، ومسافة للرموز
uint16_t normalChar(uint32_t c) {
  if ((c >= 0x64B && c <= 0x65F) || c == 0x670 || c == 0x640) return 0;
  if (c == 0x623 || c == 0x625 || c == 0x622 || c == 0x671) return 0x627;
  if (c == 0x649) return 0x64A;
  if (c == 0x629) return 0x647;
  if (c >= 0x660 && c <= 0x669) return '0' + c - 0x660;
  if (c >= 'A' && c <= 'Z') return c + 32;
  if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c >= 0x620 && c <= 0x64A) || (c >= 0x66E && c <= 0x6D3)) return c;
  return ' ';
}

int cleanText(const char *s, uint16_t *out, int size) {
  int n = 0;
  while (*s && n < size) {
    uint8_t b = *s++;
    int more = b >= 0xF0 ? 3 : b >= 0xE0 ? 2 : b >= 0xC0 ? 1 : 0;
    uint32_t c = more == 3 ? b & 7 : more == 2 ? b & 15 : more == 1 ? b & 31 : b;
    while (more-- && (*s & 0xC0) == 0x80) c = (c << 6) | (*s++ & 63);
    uint16_t x = normalChar(c);
    if (x) out[n++] = x;
  }
  // حرف مكرر 3 مرات أو أكثر يصير حرفًا واحدًا: هلاااا ← هلا
  int w = 0;
  for (int i = 0; i < n;) {
    int j = i;
    while (j < n && out[j] == out[i]) j++;
    int keep = (j - i >= 3 && !(out[i] >= '0' && out[i] <= '9')) ? 1 : j - i;
    uint16_t c = out[i];
    while (keep--) out[w++] = c;
    i = j;
  }
  return w;
}

int understand(const char *text) {
  static uint16_t t[300];
  static int found[600];
  int n = cleanText(text, t, 300), count = 0, words = 0;
  float familiar = 0;
  auto add = [&](int f) {
    for (int i = 0; i < count; i++) if (found[i] == f) return;
    if (count < 600) found[count++] = f;
  };
  for (int i = 0; i < n;) {
    if (t[i] == ' ') { i++; continue; }
    int end = i;
    while (end < n && t[end] != ' ') end++;
    int from = (end - i > 4 && t[i] == 0x627 && t[i + 1] == 0x644) ? i + 2 : i, len = end - from;
    uint32_t h = hashAdd(hashAdd(2166136261u, 'w'), ':');
    for (int k = from; k < end; k++) h = hashAdd(h, t[k]);
    int whole = findFeature(h), known = 0;
    if (whole >= 0) add(whole);
    auto at = [&](int k) -> uint16_t { return k == 0 ? '^' : k > len ? '$' : t[from + k - 1]; };
    for (int k = 0; k < len; k++) {
      int f = findFeature(hashAdd(hashAdd(hashAdd(2166136261u, at(k)), at(k + 1)), at(k + 2)));
      if (f >= 0) { known++; add(f); }
    }
    familiar += whole >= 0 ? 1 : (float)known / len;
    words++;
    i = end;
  }
  float scale = count ? W1_SCALE / sqrtf(count) : 0, top = -1e9, total = 0;
  for (int j = 0; j < HIDDEN; j++) {
    int32_t sum = 0;
    for (int i = 0; i < count; i++) sum += W1[found[i] * HIDDEN + j];
    neurons[j] = tanhf(sum * scale + BIAS1[j]);
  }
  int best = 0;
  for (int k = 0; k < TOPICS; k++) {
    probs[k] = BIAS2[k];
    for (int j = 0; j < HIDDEN; j++) probs[k] += neurons[j] * W2[j][k];
    if (probs[k] > top) { top = probs[k]; best = k; }
  }
  for (int k = 0; k < TOPICS; k++) total += (probs[k] = expf(probs[k] - top));
  for (int k = 0; k < TOPICS; k++) probs[k] /= total;
  bool sure = words && probs[best] >= MIN_PROB && familiar / words >= MIN_FAMILIAR;
  return sure ? best : UNKNOWN;
}

// ---------- الوجه (شاشة SSD1306) ----------
void oledCommand(uint8_t c) {
  Wire.beginTransmission(OLED); Wire.write((uint8_t)0); Wire.write(c); Wire.endTransmission();
}
void oledBegin() {
  const uint8_t setup[] = {0xAE, 0xD5, 0x80, 0xA8, 63, 0xD3, 0, 0x40, 0x8D, 0x14, 0x20, 0, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF};
  for (uint8_t c : setup) oledCommand(c);
}
void oledShow() {
  const uint8_t area[] = {0x21, 0, 127, 0x22, 0, 7};
  for (uint8_t c : area) oledCommand(c);
  for (int i = 0; i < 1024; i += 16) {
    Wire.beginTransmission(OLED); Wire.write((uint8_t)0x40); Wire.write(screen + i, 16); Wire.endTransmission();
  }
}
void dot(int x, int y, bool on) {
  if (x < 0 || y < 0 || x > 127 || y > 63) return;
  if (on) screen[x + y / 8 * 128] |= 1 << (y & 7); else screen[x + y / 8 * 128] &= ~(1 << (y & 7));
}
void disc(int cx, int cy, int r, bool on) {
  for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r / 2) dot(cx + x, cy + y, on);
}
void drawFace(Mood mood, bool blink, bool talk) {
  memset(screen, 0, sizeof screen);
  for (int side = -1; side <= 1; side += 2) {
    int x = 64 + side * 28, r = mood == PUZZLED && side == 1 ? 8 : 12;
    if (blink) { for (int i = -12; i <= 12; i++) for (int k = 0; k < 3; k++) dot(x + i, 21 + k, true); continue; }
    disc(x, 21, r, true);
    disc(x + 3, 18, 3, false);
    if (mood == HAPPY) disc(x, 34, 11, false);  // عيون ضاحكة
    if (mood == SAD) for (int i = -13; i <= 13; i++) for (int y = 6; y < 15 + side * i / 3; y++) dot(x + i, y, false);
  }
  // رموش وفيونكة
  for (int side = -1; side <= 1; side += 2) {
    for (int n = 0; n < 2; n++) for (int i = 0; i < 5; i++) for (int k = 0; k < 2; k++)
      dot(64 + side * (28 + (n ? 13 + i : 9 + i)) , (blink ? 21 : (n ? 15 : 11)) - i + (n ? i / 2 : 0) + k, true);
    for (int i = 2; i < 11; i++) for (int y = -i / 2; y <= i / 2; y++) dot(64 + side * i, 6 + y, true);
  }
  disc(64, 6, 2, true);
  if (talk) { disc(64, 44, 6, true); disc(64, 44, 3, false); }
  else for (int i = -12; i <= 12; i++) {
    int bend = mood == PUZZLED ? (int)(2 * sinf(i * 0.6f)) : mood == SAD ? i * i / 24 : -i * i / (mood == HAPPY ? 16 : 30);
    for (int k = 0; k < 3; k++) dot(64 + i, 45 + bend + k, true);
  }
  // صف النقط تحت: نشاط الخلايا المخفية الحقيقي
  for (int j = 0; j < HIDDEN; j++) disc(64 - (HIDDEN - 1) * 6 + j * 12, 60, (int)roundf(fabsf(neurons[j]) * 3), true);
  oledShow();
}

// ---------- الحركة والصوت ----------
void arms(int left, int right, int ms) {  // زوايا من 0 إلى 180
  for (int t = 0; t < ms; t += 20) {
    int l = 1000 + left * 1000 / 180, r = 1000 + right * 1000 / 180;
    digitalWrite(LEFT_ARM, HIGH); delayMicroseconds(l); digitalWrite(LEFT_ARM, LOW);
    digitalWrite(RIGHT_ARM, HIGH); delayMicroseconds(r); digitalWrite(RIGHT_ARM, LOW);
    delay(16);
  }
}
void beep(int hz, int ms) { tone(BUZZER, hz, ms); delay(ms + 20); }

void respond(const char *text) {
  int k = understand(text);
  const Topic &t = topics[k];
  int options = 0;
  while (options < 3 && t.replies[options]) options++;
  Serial.printf("\nانت: %s\nليبيا: %s\n", text, t.replies[random(options)]);
  Serial.printf("(الموضوع: %s، الاحتمال %d%%)\n> ", t.name, (int)roundf(probs[k] * 100));
  for (int i = 0; i < 3; i++) {
    drawFace(t.mood, false, true); beep(t.mood == SAD ? 330 - i * 40 : 520 + i * 130, 70);
    drawFace(t.mood, false, false); delay(60);
  }
  if (t.wave) for (int i = 0; i < 3; i++) { arms(90, 160, 260); arms(90, 110, 260); }
  else if (t.mood == HAPPY) { arms(30, 150, 350); arms(90, 90, 350); }
  else if (t.mood == PUZZLED) { arms(90, 140, 400); }
  arms(90, 90, 300);
}

// ---------- البداية والتشغيل ----------
const char *samples[] = {"السلام عليكم", "كم لاعب في الخماسي", "احكيلي نكتة", "اعطيني خطة", "كيف تفكر", "ما هي عاصمة فرنسا", "انتي غبية", "شكرا", "مع السلامة"};
const int SAMPLES = sizeof samples / sizeof *samples;
char line[400];
int used = 0, nextSample = 0;
unsigned long lastChar = 0, nextBlink = 3000;

void setup() {
  Serial.begin(115200);
  pinMode(LEFT_ARM, OUTPUT); pinMode(RIGHT_ARM, OUTPUT); pinMode(BUTTON, INPUT_PULLUP);
  decode64(HASH64, (uint8_t *)vocabHash, sizeof vocabHash);
  decode64(W64, (uint8_t *)W1, sizeof W1);
  Wire.begin(SDA_PIN, SCL_PIN); Wire.setClock(400000);
  oledBegin();
  drawFace(HAPPY, false, false);
  arms(90, 90, 400);
  Serial.println("\nأنا ليبيا! اضغط الزر، أو اكتب لي كلامًا، أو رقمًا من 1 إلى 9:");
  for (int i = 0; i < SAMPLES; i++) Serial.printf("  %d) %s\n", i + 1, samples[i]);
  Serial.print("> ");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    lastChar = millis();
    if (c == '\n' || c == '\r') { lastChar = 0; break; }
    if (used < (int)sizeof line - 1) line[used++] = c;
  }
  // تنتهي الرسالة بسطر جديد، أو بعد نصف ثانية من آخر حرف
  if (used && (lastChar == 0 || millis() - lastChar > 500)) {
    line[used] = 0;
    if (used == 1 && line[0] >= '1' && line[0] <= '9') respond(samples[line[0] - '1']);
    else respond(line);
    used = 0;
  }
  if (digitalRead(BUTTON) == LOW) {
    respond(samples[nextSample]);
    nextSample = (nextSample + 1) % SAMPLES;
    while (digitalRead(BUTTON) == LOW) delay(10);
    delay(30);
  }
  if (millis() > nextBlink) {
    drawFace(CALM, true, false); delay(120); drawFace(CALM, false, false);
    nextBlink = millis() + 2500 + random(2500);
  }
  delay(5);
}
