// تجربة أولى: لو وميض الضوء وظهر الكلام، فالموقع يشغّل كودك أنت
void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);  // الضوء الأزرق على لوحة ESP32 DevKit V1
}
void loop() {
  Serial.println("ليبيا صحت!");
  digitalWrite(2, HIGH);
  delay(500);
  digitalWrite(2, LOW);
  delay(500);
}
