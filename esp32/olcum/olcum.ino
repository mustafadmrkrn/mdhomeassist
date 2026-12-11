#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <U8g2lib.h>
#include <DHT.h>
#include <time.h>

const char* WIFI_ADI   = "AG_ADIN";
const char* WIFI_SIFRE = "AG_SIFREN";
const char* SB_URL     = "https://jjvjqcfvqsdmmuaesdho.supabase.co";
const char* SB_KEY     = "sb_publishable_e7NKsTflqWc7ttu3ZIM0pA_n91MYqkJ";

DHT dht(4, DHT22);
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C ekran(U8G2_R0, U8X8_PIN_NONE);

unsigned long sonGonderim = 0;
bool kayitTamam = false;

bool gonder(float t, float n) {
  if (!strlen(SB_URL) || WiFi.status() != WL_CONNECTED) return false;
  WiFiClientSecure istemci;
  istemci.setInsecure();   // sertifika dogrulamasi kapali
  HTTPClient http;
  http.begin(istemci, String(SB_URL) + "/rest/v1/olcumler");
  http.addHeader("apikey", SB_KEY);
  http.addHeader("Content-Type", "application/json");
  char veri[64];
  snprintf(veri, sizeof(veri), "{\"sicaklik\":%.1f,\"nem\":%.1f}", t, n);
  int kod = http.POST(veri);
  Serial.printf("kayit yaniti: %d\n", kod);
  http.end();
  return kod == 201;
}

void cubuk(int x, float oran) {
  oran = constrain(oran, 0.0f, 1.0f);
  ekran.drawRFrame(x, 54, 58, 9, 3);
  ekran.drawBox(x + 2, 56, int(54 * oran), 5);
}

void yuz(int x, int y, float t) {
  ekran.drawCircle(x, y, 5);
  ekran.drawPixel(x - 2, y - 2);
  ekran.drawPixel(x + 2, y - 2);

  if (t < 17) {            // soguk: titrek agiz
    for (int i = -2; i <= 2; i++)
      ekran.drawPixel(x + i, y + (i % 2 == 0 ? 2 : 1));
  } else if (t < 26) {     // iyi: gulumseme
    ekran.drawHLine(x - 1, y + 2, 3);
    ekran.drawPixel(x - 2, y + 1);
    ekran.drawPixel(x + 2, y + 1);
  } else {                 // sicak: acik agiz ve ter
    ekran.drawBox(x - 1, y + 1, 3, 3);
    ekran.drawPixel(x + 8, y - 2);
    ekran.drawBox(x + 7, y - 1, 3, 3);
  }
}

void gunAy(int x, int y) {
  struct tm z;
  if (!getLocalTime(&z, 10)) return;
  if (z.tm_hour >= 7 && z.tm_hour < 19) {       // gunduz: gunes
    ekran.drawDisc(x, y, 2);
    ekran.drawHLine(x - 5, y, 2); ekran.drawHLine(x + 4, y, 2);
    ekran.drawVLine(x, y - 5, 2); ekran.drawVLine(x, y + 4, 2);
    ekran.drawPixel(x - 4, y - 4); ekran.drawPixel(x + 4, y - 4);
    ekran.drawPixel(x - 4, y + 4); ekran.drawPixel(x + 4, y + 4);
  } else {                                       // gece: ay
    ekran.drawDisc(x, y, 4);
    ekran.setDrawColor(0);
    ekran.drawDisc(x + 3, y - 2, 3);
    ekran.setDrawColor(1);
    ekran.drawPixel(x + 6, y - 4);
    ekran.drawPixel(x + 7, y + 2);
  }
}

void ciz(float t, float n) {
  char s[16];
  ekran.clearBuffer();
  ekran.setFont(u8g2_font_6x10_tf);

  struct tm z;
  if (getLocalTime(&z, 10)) strftime(s, sizeof(s), "%H:%M", &z);
  else strcpy(s, "--:--");
  ekran.drawStr(0, 9, s);
  if (kayitTamam) ekran.drawStr(50, 9, "KAYIT");

  int guc = 0;
  if (WiFi.status() == WL_CONNECTED) {
    int r = WiFi.RSSI();
    guc = r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : 1;
  }
  for (int i = 0; i < 4; i++) {
    int h = 3 + i * 2;
    if (i < guc) ekran.drawBox(110 + i * 5, 10 - h, 3, h);
    else ekran.drawPixel(111 + i * 5, 9);
  }
  gunAy(40, 5);
  yuz(94, 5, t);
  ekran.drawHLine(0, 12, 128);
  ekran.drawVLine(63, 15, 49);

  ekran.setFont(u8g2_font_5x8_tf);
  ekran.drawUTF8(2, 22, "SICAKLIK °C");
  ekran.drawStr(69, 22, "NEM %");

  ekran.setFont(u8g2_font_logisoso22_tn);
  snprintf(s, sizeof(s), "%.1f", t);
  ekran.drawStr(2, 49, s);
  snprintf(s, sizeof(s), "%.0f", n);
  ekran.drawStr(76, 49, s);

  cubuk(1, t / 40.0);
  cubuk(68, n / 100.0);
  ekran.sendBuffer();
}

void hataEkrani() {
  ekran.clearBuffer();
  ekran.setFont(u8g2_font_6x10_tf);
  ekran.drawStr(0, 20, "Sensor okunamadi");
  ekran.drawStr(0, 35, "DATA pini GPIO4?");
  ekran.drawStr(0, 50, WiFi.status() == WL_CONNECTED ? "WiFi: bagli" : "WiFi: yok");
  ekran.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  ekran.begin();

  ekran.clearBuffer();
  ekran.setFont(u8g2_font_6x10_tf);
  ekran.drawStr(0, 30, "Baslatiliyor...");
  ekran.sendBuffer();

  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  configTime(3 * 3600, 0, "pool.ntp.org");
}

void loop() {
  float t = dht.readTemperature();
  float n = dht.readHumidity();
  Serial.printf("t=%.1f n=%.1f wifi=%d\n", t, n, WiFi.status() == WL_CONNECTED);

  if (!isnan(t) && !isnan(n)) {
    if (sonGonderim == 0 || millis() - sonGonderim >= 300000UL) {
      kayitTamam = gonder(t, n);
      if (kayitTamam) sonGonderim = millis();
    }
    ciz(t, n);
  } else {
    hataEkrani();
  }
  delay(3000);
}
