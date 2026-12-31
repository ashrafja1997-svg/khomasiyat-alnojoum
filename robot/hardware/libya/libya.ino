// ليبيا على شريحة ESP32: وجه على شاشة، ذراعان، صوت، وعقل عصبي داخل الشريحة بلا إنترنت.
// هذا الملف مولّد من hardware/build.js، فالتعديل الدائم يكون في template.ino و data.js
#include <Arduino.h>
#include <Wire.h>
#include <math.h>

const int SDA_PIN = 21, SCL_PIN = 22, LEFT_ARM = 18, RIGHT_ARM = 19, BUZZER = 25, BUTTON = 26;
const int OLED = 0x3C;

enum Mood { CALM, HAPPY, SAD, PUZZLED };
struct Topic { const char *id; const char *name; Mood mood; bool wave; const char *replies[3]; };

const int VOCAB = 1221, HIDDEN = 8, TOPICS = 21, UNKNOWN = 20;
const float W1_SCALE = 0.0158977f, MIN_PROB = 0.4f, MIN_FAMILIAR = 0.5f;
const Topic topics[TOPICS] = {
  {"greet", "سلام", HAPPY, true, {"أهلا بيك! أنا ليبيا. اسألني عن الخماسي، أو اطلب نكتة.", "مرحبتين! شن نقدر نساعدك فيه؟"}},
  {"how", "سؤال عن الحال", CALM, false, {"تمام الحمد لله، وكل خلاياي شغالة. وانت؟", "باهي هلبا! وانت كيف حالك؟"}},
  {"fine", "كل شيء بخير", HAPPY, false, {"يفرحني هذا! تحب نحكو على الكورة؟", "الحمد لله دايمًا."}},
  {"who", "من أنا", CALM, false, {"أنا ليبيا، روبوتة صغيرة عقلي شبكة عصبية داخل هذه الشريحة."}},
  {"can", "قدراتي", CALM, false, {"نعرف قوانين الخماسي والخطط والتمارين، ونحكي نكت، ونحرك ذراعيّ."}},
  {"how_ai", "كيف أفكر", CALM, false, {"نقسّم كلامك إلى مقاطع، تمر على 8 خلايا، ويطلع احتمال لكل موضوع. النقط تحت وجهي هي خلاياي."}},
  {"players", "عدد اللاعبين", CALM, false, {"خمسة لكل فريق، والحارس واحد منهم. والتبديلات في كرة الصالات مفتوحة بلا عدد محدد."}},
  {"time_match", "مدة المباراة", CALM, false, {"شوطان، كل شوط 20 دقيقة، والساعة توقف كل ما وقف اللعب. هذا في كرة الصالات الرسمية؛ مباريات الأصحاب على راحتكم."}},
  {"offside", "التسلل", CALM, false, {"ما فيش تسلل في كرة الصالات. اوقف وين ما تبي!"}},
  {"fouls", "الأخطاء", CALM, false, {"الأخطاء المباشرة تتجمع على الفريق في كل شوط، ومن الخطأ السادس ياخذ الخصم ضربة حرة بلا حائط. أما ضربة الجزاء فمن 6 أمتار."}},
  {"pitch", "الملعب والكرة", CALM, false, {"المرمى عرضه 3 أمتار وارتفاعه متران، والكرة مقاس 4 وارتدادها أقل. والملعب الدولي طوله 38 إلى 42 متر وعرضه 20 إلى 25."}},
  {"tactics", "الخطط", CALM, false, {"ابدأ بالماسة 1-2-1: مدافع، جناحان، ومهاجم. توازن بين الدفاع والهجوم.", "جرّب المربع 2-2: سهلة وتقفل الوسط، لكن اتفقوا من يرجع لما تضيع الكرة."}},
  {"training", "التدريب", CALM, false, {"10 دقائق كل يوم: تمرير على حائط بالقدمين، لمستان فقط لكل كرة. بعدها 10 تسديدات على زاوية تختارها قبل ما تضرب.", "تمرين المثلث: ثلاثة لاعبين، تمرّر وتتحرك فورًا لمكان جديد. يعلّمك أهم شيء في الخماسي: الحركة بلا كرة."}},
  {"joke", "نكتة", HAPPY, false, {"ليش الروبوت ما يلعبش حارس؟ لأن كل ما تجيه كرة يقول: جاري التحميل...", "واحد سأل الحارس: كم هدف دخل فيك؟ قال: ما نعرفش، أنا نحرس مش نحسب!", "مدرب قال للاعب: العب بعقلك. قال له: يا كابتن، خليته في غرفة الملابس!"}},
  {"clock", "الوقت", PUZZLED, false, {"ما عنديش ساعة في جسمي توا."}},
  {"date", "التاريخ", PUZZLED, false, {"ما عنديش تقويم في جسمي توا."}},
  {"thanks", "شكر", HAPPY, false, {"العفو! في الخدمة.", "الله يبارك فيك."}},
  {"praise", "مدح", HAPPY, false, {"خجلتني! حتى خلاياي احمرّت.", "هذا من ذوقك. علّمني أكثر ونزيد نتحسن."}},
  {"insult", "زعل", SAD, false, {"معاك حق، عقلي صغير. زيدني أمثلة ونتحسن."}},
  {"bye", "وداع", HAPPY, true, {"مع السلامة! نستناك.", "في أمان الله."}},
  {"unknown", "لا أعرف", PUZZLED, false, {"هذه ما نعرفهاش.", "خارج معرفتي توا."}},
};
const float BIAS1[HIDDEN] = {-0.0293063f, -0.229812f, -0.185495f, 0.231044f, 0.117789f, -0.249322f, 0.0663708f, 0.0426228f};
const float BIAS2[TOPICS] = {0.386558f, 0.435183f, -0.119632f, -1.16643f, 1.16925f, -0.562201f, -0.830698f, -0.898759f, 0.196381f, -0.119326f, -0.332206f, -0.230893f, 0.660386f, -0.155648f, 0.163273f, -1.29872f, 0.253119f, 0.233339f, -0.0342867f, 0.508065f, 1.74324f};
const float W2[HIDDEN][TOPICS] = {
  {-3.45736f, -2.06303f, -0.631061f, -5.16706f, -2.69075f, 0.777904f, 2.21534f, 1.28373f, -2.81242f, 2.58997f, -1.12106f, 3.28314f, -0.0168363f, -2.40328f, 2.61926f, 3.6501f, 3.29712f, 2.18448f, -3.09116f, 1.45828f, 1.24966f},
  {0.325667f, 4.47858f, -0.977416f, 1.71807f, 5.05229f, 0.282307f, -1.48855f, -3.11389f, -3.35582f, 1.01543f, -1.00672f, -2.4652f, 3.5279f, -0.621709f, 0.81463f, 2.45687f, 1.35035f, -0.484383f, -1.66059f, -3.68766f, -1.0345f},
  {-1.06655f, -1.75019f, -2.20896f, -1.46868f, 0.500479f, -4.02701f, 3.05074f, 0.173439f, 1.20204f, -1.30135f, 1.68815f, -0.30597f, 2.42728f, 2.71639f, -0.3868f, 3.57264f, -0.44329f, -4.11983f, -1.64303f, -1.47291f, 4.12057f},
  {3.12772f, 2.82576f, 2.12849f, -2.94353f, -1.26959f, 3.67274f, 0.534577f, -2.76747f, -1.38009f, -1.50345f, 1.54302f, 2.01657f, 1.30498f, 1.70927f, -2.72909f, 2.23318f, -3.23536f, -3.44413f, -2.85758f, 1.83208f, 0.0991547f},
  {-2.776f, 2.68577f, -1.66731f, 2.30691f, -2.5919f, 1.17781f, -2.57565f, -1.90225f, 1.74131f, -4.31522f, 2.88967f, 2.94948f, 0.94247f, -2.24813f, -0.728336f, 1.17186f, 2.43484f, 2.86395f, -1.42452f, -3.62716f, 2.31805f},
  {2.19854f, 0.38507f, -4.00992f, -1.36419f, 1.93391f, 1.17359f, 2.52074f, 2.37522f, 3.37997f, -2.17578f, -1.38432f, 0.904927f, -1.75496f, -2.09999f, 4.26059f, -1.1002f, 0.136124f, -1.20925f, -3.46755f, -0.821667f, -0.737125f},
  {-1.2573f, 1.05314f, -2.95957f, 3.18368f, 0.393145f, 3.67268f, -2.70825f, -2.2789f, -0.828908f, -3.33379f, -4.63175f, -1.89484f, -2.87356f, 2.75477f, 2.64151f, -0.054828f, -1.85026f, 1.05336f, 2.576f, 1.72427f, 4.88487f},
  {2.51234f, 2.67692f, -2.70225f, -2.79458f, -1.70817f, -2.76755f, 2.58466f, -2.93498f, 1.20128f, 1.83815f, 1.87309f, -2.84333f, -3.5252f, -3.39804f, -1.41512f, 3.56922f, 3.83042f, -0.978993f, 2.50939f, 1.2721f, 0.775794f},
};
const char HASH64[] =
  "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"
  "vW7C/pyqEP+FYzr/id0+/yhi6/8CDv//";
const char W64[] =
  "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";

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
