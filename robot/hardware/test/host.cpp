#include "../libya/libya.ino"
#include <iostream>
#include <string>
int main(int argc, char **) {
  decode64(HASH64, (uint8_t *)vocabHash, sizeof vocabHash);
  decode64(W64, (uint8_t *)W1, sizeof W1);
  if (argc > 1) {  // رسم كل الوجوه
    understand("احكيلي نكتة");
    for (Mood m : {CALM, HAPPY, SAD, PUZZLED, ANGRY, SURPRISED, LOVE, SLEEPY}) {
      drawFace(m, false, false);
      for (int y = 0; y < 64; y++) { for (int x = 0; x < 128; x++) putchar(screen[x + y / 8 * 128] >> (y & 7) & 1 ? '1' : '0'); putchar('\n'); }
    }
    return 0;
  }
  std::string s;
  while (std::getline(std::cin, s)) { int k = understand(s.c_str()); printf("%s %.4f\n", topics[k].id, probs[k]); }
}
