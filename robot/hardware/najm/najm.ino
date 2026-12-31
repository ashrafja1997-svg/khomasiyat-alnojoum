// نجم على شريحة ESP32: وجه على شاشة، ذراعان، صوت، وعقل عصبي داخل الشريحة بلا إنترنت.
// هذا الملف مولّد من hardware/build.js، فالتعديل الدائم يكون في template.ino و data.js
#include <Arduino.h>
#include <Wire.h>
#include <math.h>

const int SDA_PIN = 21, SCL_PIN = 22, LEFT_ARM = 18, RIGHT_ARM = 19, BUZZER = 25, BUTTON = 26;
const int OLED = 0x3C;

enum Mood { CALM, HAPPY, SAD, PUZZLED };
struct Topic { const char *id; const char *name; Mood mood; bool wave; const char *replies[3]; };

const int VOCAB = 1211, HIDDEN = 8, TOPICS = 21, UNKNOWN = 20;
const float W1_SCALE = 0.0150021f, MIN_PROB = 0.4f, MIN_FAMILIAR = 0.5f;
const Topic topics[TOPICS] = {
  {"greet", "سلام", HAPPY, true, {"أهلا بيك! أنا نجم. اسألني عن الخماسي، أو اطلب نكتة.", "مرحبتين! شن نقدر نساعدك فيه؟"}},
  {"how", "سؤال عن الحال", CALM, false, {"تمام الحمد لله، وكل خلاياي شغالة. وانت؟", "باهي هلبا! وانت كيف حالك؟"}},
  {"fine", "كل شيء بخير", HAPPY, false, {"يفرحني هذا! تحب نحكو على الكورة؟", "الحمد لله دايمًا."}},
  {"who", "من أنا", CALM, false, {"أنا نجم، روبوت صغير عقلي شبكة عصبية داخل هذه الشريحة."}},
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
const float BIAS1[HIDDEN] = {0.0225044f, 0.0865192f, 0.249545f, -0.115364f, 0.278296f, -0.131564f, 0.0640832f, -0.076429f};
const float BIAS2[TOPICS] = {0.476994f, 0.146973f, -0.448763f, -0.0865015f, 0.970017f, -0.485454f, -0.535427f, -0.89113f, -0.0844146f, -0.251729f, 0.225247f, -0.2407f, -0.45917f, -0.643813f, -0.065829f, -0.167106f, -0.574961f, 0.693514f, 0.273256f, 0.995992f, 1.153f};
const float W2[HIDDEN][TOPICS] = {
  {-2.04034f, 3.3552f, 3.20938f, 2.09358f, -0.64347f, 0.691601f, -3.26871f, 1.65482f, -0.0907624f, -2.01051f, -4.09989f, -1.33926f, -2.18656f, 2.40268f, -0.440604f, 2.38189f, 2.97641f, 3.81633f, -0.732098f, -1.07713f, -4.66193f},
  {-0.868538f, 3.99838f, -0.616347f, -2.52495f, 1.51565f, 1.39097f, -1.65723f, -3.34196f, -3.22181f, -0.68395f, -3.16005f, -0.391733f, 1.78134f, 2.80504f, -0.706262f, 2.78795f, -0.13348f, -0.628943f, 3.1422f, -3.67265f, 3.52713f},
  {2.13037f, -0.0215855f, 4.12996f, -4.10868f, -1.89082f, -3.06692f, -1.61915f, -2.51643f, 1.7691f, 2.25922f, -2.71795f, -1.37653f, -3.45972f, 3.64477f, 1.26064f, 0.384966f, 3.13644f, -1.98472f, -1.4647f, 2.92678f, 2.49801f},
  {4.26111f, 1.7997f, 2.64839f, 0.408646f, -2.80129f, 1.09233f, 0.940074f, 2.03065f, -2.05226f, -1.81331f, 0.0688839f, -2.28118f, -2.29926f, -2.59169f, 2.73224f, 2.94921f, -3.2055f, -3.91383f, 2.79098f, -0.0741134f, -0.937984f},
  {1.37775f, 1.30896f, -0.0180048f, -1.17056f, -3.76289f, 2.30494f, -2.52577f, -1.81242f, -0.724374f, -3.56539f, 1.41244f, 4.12042f, 3.67478f, -0.920608f, -4.27649f, -0.854117f, 2.61011f, 1.01509f, 0.520309f, 3.12101f, 0.820626f},
  {3.34473f, 3.60774f, -2.33402f, 2.75162f, 3.22014f, 2.1348f, -0.534102f, -2.56567f, 3.76302f, -2.62769f, 0.0261743f, 2.02226f, -2.70445f, -1.45405f, 1.4313f, -1.87093f, -0.665848f, -2.1205f, -2.79881f, -2.01655f, -0.750469f},
  {-0.301831f, -1.87691f, -0.8999f, -1.58957f, -0.879946f, 3.87247f, 2.91002f, -1.14875f, 3.25512f, -2.15027f, -1.53142f, -4.01248f, 1.40935f, 2.56224f, -0.422676f, 2.29249f, -0.922437f, -0.355695f, -3.61244f, 0.687387f, 2.3543f},
  {2.60036f, 0.874043f, -2.24693f, -2.77825f, 0.956782f, -3.21539f, 2.68015f, 1.78452f, -0.19342f, 1.69784f, -2.24971f, 2.41182f, 1.81399f, -1.83571f, -3.55478f, 2.17048f, 4.1114f, -1.80082f, -0.529053f, 0.223029f, -2.01519f},
};
const char HASH64[] =
  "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";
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
  Serial.printf("\nانت: %s\nنجم: %s\n", text, t.replies[random(options)]);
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
const char *samples[] = {"السلام عليكم", "كم لاعب في الخماسي", "احكيلي نكتة", "اعطيني خطة", "كيف تفكر", "ما هي عاصمة فرنسا", "انت غبي", "شكرا", "مع السلامة"};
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
  Serial.println("\nأنا نجم! اضغط الزر، أو اكتب لي كلامًا، أو رقمًا من 1 إلى 9:");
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
