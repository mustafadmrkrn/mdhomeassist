#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <U8g2lib.h>
#include <DHT.h>
#include <time.h>
#include <math.h>

const char* WIFI_ADI   = "AG_ADIN";
const char* WIFI_SIFRE = "AG_SIFREN";
const char* SB_URL     = "https://jjvjqcfvqsdmmuaesdho.supabase.co";
const char* SB_KEY     = "sb_publishable_e7NKsTflqWc7ttu3ZIM0pA_n91MYqkJ";

// 1: tek buyuk sicaklik ekrani   2: donen sayfalar (sicaklik, nem, saat)
const int TASARIM = 2;

DHT dht(4, DHT22);
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C ekran(U8G2_R0, U8X8_PIN_NONE);

float sic = NAN, nem = NAN;
int hataSayisi = 0;
unsigned long sonOkuma = 0, sonDeneme = 0;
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

// ---------- cizim yardimcilari ----------

void yuz(int x, int y, int r, float t) {
  ekran.drawCircle(x, y, r);
  int g = r * 4 / 10, gy = r * 3 / 10, e = r > 7 ? 3 : 2;
  ekran.drawBox(x - g - e / 2, y - gy - e / 2, e, e);
  ekran.drawBox(x + g - e / 2, y - gy - e / 2, e, e);
  int m = r / 2;
  if (t < 17) {            // soguk: titrek agiz
    for (int i = -m; i <= m; i++)
      ekran.drawPixel(x + i, y + m + ((i & 1) ? 1 : 0));
  } else if (t < 26) {     // iyi: gulumseme
    for (int i = -m; i <= m; i++) {
      int yy = y + m - (i * i) / r;
      ekran.drawPixel(x + i, yy);
      if (r > 7) ekran.drawPixel(x + i, yy + 1);
    }
  } else {                 // sicak: acik agiz ve ter damlasi
    ekran.drawBox(x - r / 4, y + r / 3, r / 2 + 1, r / 3 + 1);
    ekran.drawDisc(x + r + 2, y - r / 2, 1);
    ekran.drawPixel(x + r + 2, y - r / 2 - 2);
  }
}

void gunAy(int x, int y, int r, bool gunduzMu) {
  if (gunduzMu) {                                  // gunes
    ekran.drawDisc(x, y, r / 2);
    for (int k = 0; k < 8; k++) {
      float a = k * 0.7854f;
      ekran.drawLine(x + (int)roundf(cosf(a) * r * 0.7f), y + (int)roundf(sinf(a) * r * 0.7f),
                     x + (int)roundf(cosf(a) * r),        y + (int)roundf(sinf(a) * r));
    }
  } else {                                         // ay
    ekran.drawDisc(x, y, r);
    ekran.setDrawColor(0);
    ekran.drawDisc(x + r * 3 / 4, y - r / 2, r * 3 / 4);
    ekran.setDrawColor(1);
  }
}

void ustSag() {
  if (kayitTamam) ekran.drawDisc(96, 5, 2); else ekran.drawCircle(96, 5, 2);
  int guc = 0;
  if (WiFi.status() == WL_CONNECTED) {
    int r = WiFi.RSSI();
    guc = r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : 1;
  }
  for (int i = 0; i < 4; i++) {
    int h = 3 + i * 2;
    if (i < guc) ekran.drawBox(106 + i * 5, 10 - h, 3, h);
    else ekran.drawPixel(107 + i * 5, 9);
  }
}

void hataEkrani() {
  ekran.clearBuffer();
  ekran.setFont(u8g2_font_6x10_tf);
  ekran.drawStr(0, 20, "Sensor okunamadi");
  ekran.drawStr(0, 35, "DATA pini GPIO4?");
  ekran.drawStr(0, 50, WiFi.status() == WL_CONNECTED ? "WiFi: bagli" : "WiFi: yok");
  ekran.sendBuffer();
}

// ---------- tasarim 1: tek buyuk sicaklik ----------

void tasarim1(bool zOk, struct tm &z, bool gun) {
  char s[16];
  ekran.clearBuffer();
  ekran.setFont(u8g2_font_6x10_tf);
  if (zOk) strftime(s, sizeof(s), "%H:%M", &z); else strcpy(s, "--:--");
  ekran.drawStr(0, 9, s);
  if (zOk) gunAy(60, 5, 5, gun);
  ustSag();
  ekran.drawHLine(0, 12, 128);

  ekran.setFont(u8g2_font_logisoso38_tn);
  snprintf(s, sizeof(s), "%.1f", sic);
  int w = ekran.getStrWidth(s);
  ekran.drawStr(0, 52, s);
  ekran.setFont(u8g2_font_6x10_tf);
  ekran.drawUTF8(w + 3, 28, "°C");
  yuz(112, 33, 10, sic);

  snprintf(s, sizeof(s), "NEM %%%.0f", nem);
  ekran.drawStr(0, 63, s);
  ekran.drawRFrame(50, 55, 77, 8, 2);
  ekran.drawBox(52, 57, (int)(73 * constrain(nem, 0.0f, 100.0f) / 100.0f), 4);
  ekran.sendBuffer();
}

// ---------- tasarim 2: donen sayfalar ----------

void sayfaBas(const char* baslik) {
  ekran.setFont(u8g2_font_6x10_tf);
  ekran.drawUTF8(0, 9, baslik);
  ustSag();
  ekran.drawHLine(0, 12, 128);
}

void noktalar(int aktif) {
  for (int i = 0; i < 3; i++) {
    int x = 56 + i * 8;
    if (i == aktif) ekran.drawDisc(x, 61, 2); else ekran.drawCircle(x, 61, 1);
  }
}

void tasarim2(bool zOk, struct tm &z, bool gun) {
  const char* gunler[] = {"PAZ", "PZT", "SAL", "CAR", "PER", "CUM", "CMT"};
  const char* aylar[]  = {"OCA", "SUB", "MAR", "NIS", "MAY", "HAZ", "TEM", "AGU", "EYL", "EKI", "KAS", "ARA"};
  char s[24];
  int sayfa = (millis() / 4000) % 3;
  ekran.clearBuffer();

  if (sayfa == 0) {                                   // sicaklik
    sayfaBas("SICAKLIK °C");
    ekran.setFont(u8g2_font_logisoso38_tn);
    snprintf(s, sizeof(s), "%.1f", sic);
    ekran.drawStr(2, 56, s);
    yuz(106, 37, 14, sic);
  } else if (sayfa == 1) {                            // nem
    sayfaBas("NEM %");
    ekran.setFont(u8g2_font_logisoso38_tn);
    snprintf(s, sizeof(s), "%.0f", nem);
    ekran.drawStr(2, 56, s);
    ekran.drawDisc(100, 40, 11);                      // su damlasi
    ekran.drawTriangle(100, 16, 91, 34, 109, 34);
  } else {                                            // saat
    if (zOk) snprintf(s, sizeof(s), "%s %d %s", gunler[z.tm_wday], z.tm_mday, aylar[z.tm_mon]);
    else strcpy(s, "SAAT");
    sayfaBas(s);
    if (zOk) gunAy(82, 5, 5, gun);
    ekran.setFont(u8g2_font_logisoso38_tn);
    if (zOk) strftime(s, sizeof(s), "%H:%M", &z); else strcpy(s, "--:--");
    ekran.drawStr((128 - ekran.getStrWidth(s)) / 2, 56, s);
  }
  noktalar(sayfa);
  ekran.sendBuffer();
}

// ---------- ana program ----------

void setup() {
  Serial.begin(115200);
  dht.begin();
  ekran.begin();

  ekran.clearBuffer();
  ekran.setFont(u8g2_font_6x10_tf);
  ekran.drawStr(0, 30, "Baslatiliyor...");
  ekran.sendBuffer();

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  configTime(3 * 3600, 0, "pool.ntp.org", "time.google.com");
}

void loop() {
  unsigned long simdi = millis();

  if (sonOkuma == 0 || simdi - sonOkuma >= 3000) {
    sonOkuma = simdi;
    float t = dht.readTemperature();
    float n = dht.readHumidity();
    Serial.printf("t=%.1f n=%.1f wifi=%d\n", t, n, WiFi.status() == WL_CONNECTED);
    if (!isnan(t) && !isnan(n)) {
      sic = t; nem = n; hataSayisi = 0;
      // basariliysa 5 dakikada bir, basarisizsa 30 saniyede bir dene
      unsigned long aralik = kayitTamam ? 300000UL : 30000UL;
      if (sonDeneme == 0 || simdi - sonDeneme >= aralik) {
        sonDeneme = simdi;
        kayitTamam = gonder(t, n);
      }
    } else if (++hataSayisi >= 3) {
      sic = NAN; nem = NAN;
    }
  }

  if (isnan(sic) || isnan(nem)) {
    hataEkrani();
  } else {
    struct tm z;
    bool zOk = getLocalTime(&z, 10);
    bool gun = zOk && z.tm_hour >= 7 && z.tm_hour < 19;
    if (TASARIM == 1) tasarim1(zOk, z, gun);
    else tasarim2(zOk, z, gun);
  }
  delay(200);
}
