/*
  Akilli sulama: toprak nem + DHT22 + trafik isigi + I2C LCD + role (pompa) + dokunmatik
  + Wi-Fi: olcumleri Supabase'e yazar, web panelinden (MD Schools) komut alir.

  Web komutlari:
    otomatik : toprak nemine bakar (%35 alti sular, %45'te durur) + manuel saatler calisir
    durdur   : pompa tamamen kapali; nem, takvim ve dokunmatik baslatma devre disi
  Manuel saatler: belirlenen saatte, nemden bagimsiz, secilen sure kadar sular.
  Dokunmatik: 2 dokunus = 20 sn sula, 3 dokunus = durdur.

  Kutuphaneler: DHT sensor library (Adafruit) + Adafruit Unified Sensor,
                LiquidCrystal I2C (Frank de Brabander)
*/
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>

// ---- Wi-Fi ve web (sifreni depoya gonderme) ----
const char* WIFI_ADI   = "AG_ADIN";
const char* WIFI_SIFRE = "SIFREN";
const char* SB_URL     = "https://jjvjqcfvqsdmmuaesdho.supabase.co";
const char* SB_KEY     = "sb_publishable_e7NKsTflqWc7ttu3ZIM0pA_n91MYqkJ";
const char* CIHAZ_ADI  = "sulama-1";
const unsigned long GONDERIM_ARALIGI = 30000UL;   // olcum kaydi
const unsigned long KOMUT_ARALIGI    = 10000UL;   // web komutunu sorgulama

// ---- Pinler ----
const int PIN_TOPRAK_AO  = 34;
const int PIN_TOPRAK_VCC = 19;
const int PIN_DHT        = 4;
const int PIN_KIRMIZI    = 18;
const int PIN_SARI       = 33;
const int PIN_YESIL      = 32;
const int PIN_SDA        = 21;
const int PIN_SCL        = 22;
const int PIN_ROLE1      = 26;   // pompa
const int PIN_ROLE2      = 23;   // kullanilmiyor
const int PIN_DOKUNMA    = 27;

const int ROLE_ACIK   = LOW;
const int ROLE_KAPALI = HIGH;

// ---- Kalibrasyon ve esikler ----
const int KURU_DEGER  = 4095;
const int ISLAK_DEGER = 1500;
const int KURU_ESIGI  = 35;
const int YETERLI_NEM = 45;

const unsigned long POMPA_MAX_SURE = 10000UL;   // otomatik: en fazla 10 sn
const unsigned long POMPA_BEKLEME  = 60000UL;   // iki otomatik calisma arasi 60 sn
const unsigned long MANUEL_SURE    = 20000UL;   // dokunmatik: 20 sn
const unsigned long DOKUNMA_PENCERE = 600UL;
const unsigned long DEBOUNCE       = 80UL;
const unsigned long OLCUM_ARALIGI  = 2000;
const unsigned long KOMUT_BEKLEME_ACILIS = 25000UL;  // web komutu gelmezse bu sureden sonra otomatik basla

enum Kaynak { K_YOK = 0, K_DOKUNMA = 1, K_TAKVIM = 2 };

struct Takvim { int dk; int sure; bool aktif; };

DHT dht(PIN_DHT, DHT22);
LiquidCrystal_I2C* lcd = nullptr;
bool lcdVar = false;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
volatile bool pompa = false;
volatile bool manuel = false;
volatile int  kaynak = K_YOK;
volatile bool durdurModu = false;
volatile bool komutHazir = false;
volatile int  nem = 0;
volatile int  ham = 0;
volatile float sonT = NAN, sonH = NAN;

Takvim takvim[8];
volatile int takvimSayi = 0;
int takvimSon[8] = {-1, -1, -1, -1, -1, -1, -1, -1};

bool pompaHicCalismadi = true;
unsigned long manuelBaslangic = 0, manuelSure = MANUEL_SURE;
unsigned long pompaBaslangic = 0, pompaSonBitis = 0, sonOlcum = 0;

bool oncekiDokunma = false;
int dokunusSayisi = 0;
unsigned long sonDokunusZamani = 0, sonKenarZamani = 0;

// ---------------- Web: komut alma ve kayit (ayri gorev) ----------------
void komutUygula(const char* metin) {      // ornek: "otomatik|08:00-20-1;18:30-15-0"
  const char* bar = strchr(metin, '|');
  if (!bar) return;
  size_t uz = bar - metin;
  bool dur = (uz == 6 && strncmp(metin, "durdur", 6) == 0);

  Takvim yeni[8];
  int n = 0;
  char tmp[200];
  strlcpy(tmp, bar + 1, sizeof(tmp));
  char* sp;
  for (char* p = strtok_r(tmp, ";", &sp); p && n < 8; p = strtok_r(nullptr, ";", &sp)) {
    int sa, dk, sure, ak;
    if (sscanf(p, "%d:%d-%d-%d", &sa, &dk, &sure, &ak) == 4 && sure >= 1 && sure <= 600) {
      yeni[n].dk = sa * 60 + dk;
      yeni[n].sure = sure;
      yeni[n].aktif = (ak == 1);
      n++;
    }
  }
  if (dur != durdurModu) Serial.printf("[WEB] mod: %s\n", dur ? "DURDUR" : "OTOMATIK");
  portENTER_CRITICAL(&mux);
  durdurModu = dur;
  memcpy(takvim, yeni, sizeof(Takvim) * n);
  takvimSayi = n;
  portEXIT_CRITICAL(&mux);
  komutHazir = true;
}

bool komutCek() {
  if (WiFi.status() != WL_CONNECTED) return false;
  WiFiClientSecure istemci;
  istemci.setInsecure();
  HTTPClient http;
  http.setTimeout(4000);
  http.begin(istemci, String(SB_URL) + "/rest/v1/rpc/komut_al?p_cihaz=" + CIHAZ_ADI);
  http.addHeader("apikey", SB_KEY);
  int kod = http.GET();
  if (kod == 200) {
    String s = http.getString();
    s.trim();
    if (s.length() >= 2 && s[0] == '"') s = s.substring(1, s.length() - 1);   // JSON metni
    komutUygula(s.c_str());
  } else {
    Serial.printf("[WEB] komut yaniti: %d\n", kod);
  }
  http.end();
  return kod == 200;
}

bool kayitGonder() {
  if (WiFi.status() != WL_CONNECTED) return false;
  char sic[12], hv[12];
  if (isnan(sonT)) strcpy(sic, "null"); else snprintf(sic, sizeof(sic), "%.1f", (float)sonT);
  if (isnan(sonH)) strcpy(hv, "null");  else snprintf(hv, sizeof(hv), "%.1f", (float)sonH);
  const char* kay = !pompa ? "yok" : (kaynak == K_DOKUNMA ? "dokunma" : (kaynak == K_TAKVIM ? "takvim" : "oto"));

  char govde[300];
  snprintf(govde, sizeof(govde),
    "{\"cihaz\":\"%s\",\"sicaklik\":%s,\"hava_nem\":%s,\"toprak_nem\":%d,\"toprak_ham\":%d,"
    "\"pompa\":%s,\"manuel\":%s,\"modu\":\"%s\",\"kaynak\":\"%s\"}",
    CIHAZ_ADI, sic, hv, (int)nem, (int)ham,
    pompa ? "true" : "false", manuel ? "true" : "false",
    durdurModu ? "durdur" : "otomatik", kay);

  WiFiClientSecure istemci;
  istemci.setInsecure();
  HTTPClient http;
  http.setTimeout(4000);
  http.begin(istemci, String(SB_URL) + "/rest/v1/sulama_olcum");
  http.addHeader("apikey", SB_KEY);
  http.addHeader("Content-Type", "application/json");
  int kod = http.POST(govde);
  http.end();
  Serial.printf("[WEB] kayit yaniti: %d\n", kod);
  return kod == 201;
}

void webGorevi(void*) {
  unsigned long sonKayit = 0, sonKomut = 0;
  bool sonPompa = false, sonDurdur = false, ilk = true, sonBasari = true;
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      unsigned long simdi = millis();
      if (ilk || simdi - sonKomut >= KOMUT_ARALIGI) {
        komutCek();
        sonKomut = millis();
      }
      bool p = pompa, d = durdurModu;
      // hata olursa 10 sn sonra tekrar dene (sunucuyu her saniye yormasin)
      bool tekrar = !sonBasari && millis() - sonKayit >= 10000UL;
      if (ilk || tekrar || p != sonPompa || d != sonDurdur || millis() - sonKayit >= GONDERIM_ARALIGI) {
        sonBasari = kayitGonder();
        ilk = false;
        sonKayit = millis();
        sonPompa = p;
        sonDurdur = d;
      }
    }
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

// ---------------- Yardimci fonksiyonlar ----------------
bool i2cVarMi(byte adres) {
  Wire.beginTransmission(adres);
  return Wire.endTransmission() == 0;
}

void toprakOlc() {
  digitalWrite(PIN_TOPRAK_VCC, HIGH);
  delay(50);
  long toplam = 0;
  for (int i = 0; i < 10; i++) { toplam += analogRead(PIN_TOPRAK_AO); delay(5); }
  digitalWrite(PIN_TOPRAK_VCC, LOW);
  ham = toplam / 10;
  nem = constrain(map(ham, KURU_DEGER, ISLAK_DEGER, 0, 100), 0, 100);
}

void isikAyarla() {
  digitalWrite(PIN_KIRMIZI, nem < KURU_ESIGI);
  digitalWrite(PIN_SARI,    nem >= KURU_ESIGI && nem < YETERLI_NEM);
  digitalWrite(PIN_YESIL,   nem >= YETERLI_NEM);
}

void manuelBaslat(unsigned long sureMs, int k) {
  manuel = true;
  kaynak = k;
  manuelSure = sureMs;
  manuelBaslangic = millis();
  pompa = true;
}

void pompaDurdur(const char* sebep) {
  manuel = false;
  pompa = false;
  kaynak = K_YOK;
  pompaSonBitis = millis();
  pompaHicCalismadi = false;
  digitalWrite(PIN_ROLE1, ROLE_KAPALI);
  Serial.printf("[POMPA] KAPANDI (%s)\n", sebep);
}

void pompaKontrol() {
  unsigned long simdi = millis();

  // Web'den "tamamen durdur": pompa kapali, nem sensorune bakilmaz
  if (durdurModu) {
    if (pompa) pompaDurdur("web: sistem durduruldu");
    digitalWrite(PIN_ROLE1, ROLE_KAPALI);
    return;
  }

  if (manuel) {
    if (simdi - manuelBaslangic >= manuelSure) pompaDurdur("manuel sure doldu");
    else pompa = true;
  } else if (!pompa) {
    bool komutTamam = komutHazir || simdi > KOMUT_BEKLEME_ACILIS;   // acilista web komutunu bekle
    bool beklemeBitti = pompaHicCalismadi || (simdi - pompaSonBitis >= POMPA_BEKLEME);
    if (komutTamam && nem < KURU_ESIGI && beklemeBitti) {
      pompa = true;
      kaynak = K_YOK;
      pompaBaslangic = simdi;
      pompaHicCalismadi = false;
      Serial.println("[POMPA] ACILDI (toprak kuru)");
    }
  } else {
    bool yeterli = nem >= YETERLI_NEM;
    bool sureDoldu = simdi - pompaBaslangic >= POMPA_MAX_SURE;
    if (yeterli || sureDoldu) pompaDurdur(yeterli ? "nem yeterli" : "azami sure doldu");
  }
  digitalWrite(PIN_ROLE1, pompa ? ROLE_ACIK : ROLE_KAPALI);
}

void takvimKontrol() {
  static unsigned long son = 0;
  if (millis() - son < 1000) return;
  son = millis();
  if (durdurModu) return;
  struct tm z;
  if (!getLocalTime(&z, 0)) return;           // saat henuz alinmadi
  int dk = z.tm_hour * 60 + z.tm_min;
  int anahtar = z.tm_yday * 1440 + dk;
  for (int i = 0; i < takvimSayi; i++) {
    if (takvim[i].aktif && takvim[i].dk == dk && takvimSon[i] != anahtar) {
      takvimSon[i] = anahtar;
      manuelBaslat((unsigned long)takvim[i].sure * 1000UL, K_TAKVIM);
      Serial.printf("[TAKVIM] %02d:%02d saati geldi, pompa %d sn calisacak\n", dk / 60, dk % 60, takvim[i].sure);
    }
  }
}

void dokunmaKontrol() {
  unsigned long simdi = millis();
  bool dokunma = digitalRead(PIN_DOKUNMA);
  if (dokunma && !oncekiDokunma && simdi - sonKenarZamani > DEBOUNCE) {
    sonKenarZamani = simdi;
    sonDokunusZamani = simdi;
    dokunusSayisi++;
    Serial.printf("[DOKUNMA] %d. dokunus\n", dokunusSayisi);
    if (dokunusSayisi >= 3) { pompaDurdur("3 dokunus"); dokunusSayisi = 0; }
  }
  oncekiDokunma = dokunma;
  if (dokunusSayisi > 0 && simdi - sonDokunusZamani > DOKUNMA_PENCERE) {
    if (dokunusSayisi == 2) {
      if (durdurModu) {
        Serial.println("[DOKUNMA] sistem web'den durduruldu, baslatilmadi");
      } else {
        manuelBaslat(MANUEL_SURE, K_DOKUNMA);
        Serial.println("[DOKUNMA] 2 dokunus: pompa 20 sn calisacak");
      }
    }
    dokunusSayisi = 0;
  }
}

void isikTesti() {
  const int pinler[3] = {PIN_KIRMIZI, PIN_SARI, PIN_YESIL};
  for (int i = 0; i < 3; i++) { digitalWrite(pinler[i], HIGH); delay(500); digitalWrite(pinler[i], LOW); }
}

void ekranYaz(float t, float h, bool dhtTamam) {
  if (!lcdVar) return;
  char satir[17];
  if (!dhtTamam) snprintf(satir, sizeof(satir), "DHT okunamadi");
  else snprintf(satir, sizeof(satir), "S:%.1fC H:%%%.0f", t, h);
  lcd->setCursor(0, 0);
  lcd->printf("%-16s", satir);

  const char* isik = durdurModu ? "DUR" : (nem < KURU_ESIGI ? "KIR" : (nem < YETERLI_NEM ? "SAR" : "YES"));
  char w = WiFi.status() == WL_CONNECTED ? 'W' : '-';
  snprintf(satir, sizeof(satir), "N:%%%d %s P%d%s %c", (int)nem, isik, (int)pompa, manuel ? "M" : "", w);
  lcd->setCursor(0, 1);
  lcd->printf("%-16s", satir);
}

void seriYaz(float t, float h, bool dhtTamam) {
  Serial.println("\n--- OLCUM ---");
  Serial.printf("Toprak ham ADC : %d\n", (int)ham);
  Serial.printf("Toprak nemi    : %% %d\n", (int)nem);
  if (dhtTamam) Serial.printf("Sicaklik/Nem   : %.1f C / %% %.1f\n", t, h);
  else Serial.println("DHT22          : OKUNAMADI");
  Serial.printf("Mod            : %s\n", durdurModu ? "DURDURULDU (web)" : "OTOMATIK");
  Serial.printf("Pompa          : %s%s\n", pompa ? "ACIK" : "KAPALI", manuel ? " (MANUEL)" : "");
  Serial.printf("Takvim         : %d saat tanimli\n", (int)takvimSayi);
  Serial.printf("Wi-Fi          : %s\n", WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "BAGLI DEGIL");
}

// ---------------- Setup / Loop ----------------
void setup() {
  digitalWrite(PIN_ROLE1, ROLE_KAPALI);
  digitalWrite(PIN_ROLE2, ROLE_KAPALI);
  pinMode(PIN_ROLE1, OUTPUT);   // role kapanmiyorsa: OUTPUT_OPEN_DRAIN
  pinMode(PIN_ROLE2, OUTPUT);

  Serial.begin(115200);
  delay(1000);
  Serial.println("\n[BOOT] Akilli sulama + web kontrol");

  pinMode(PIN_TOPRAK_VCC, OUTPUT);
  digitalWrite(PIN_TOPRAK_VCC, LOW);
  pinMode(PIN_KIRMIZI, OUTPUT);
  pinMode(PIN_SARI, OUTPUT);
  pinMode(PIN_YESIL, OUTPUT);
  pinMode(PIN_DOKUNMA, INPUT);
  analogReadResolution(12);
  dht.begin();

  Wire.begin(PIN_SDA, PIN_SCL);
  byte adres = 0;
  if (i2cVarMi(0x27)) adres = 0x27;
  else if (i2cVarMi(0x3F)) adres = 0x3F;
  if (adres) {
    lcd = new LiquidCrystal_I2C(adres, 16, 2);
    lcd->init();
    lcd->backlight();
    lcd->setCursor(0, 0); lcd->print("Akilli Sulama");
    lcd->setCursor(0, 1); lcd->print("Baslatiliyor...");
    lcdVar = true;
  } else {
    Serial.println("[LCD] BULUNAMADI");
  }

  isikTesti();
  toprakOlc();

  // Wi-Fi beklemeden baslar; internet olmasa da sulama calisir
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  configTzTime("<+03>-3", "pool.ntp.org", "time.google.com");   // Turkiye saati (takvim icin)
  xTaskCreatePinnedToCore(webGorevi, "web", 10240, nullptr, 1, nullptr, 0);
  delay(500);
}

void loop() {
  dokunmaKontrol();
  takvimKontrol();
  pompaKontrol();

  if (millis() - sonOlcum >= OLCUM_ARALIGI) {
    sonOlcum = millis();
    toprakOlc();
    isikAyarla();

    float t = dht.readTemperature();
    float h = dht.readHumidity();
    bool dhtTamam = !(isnan(t) || isnan(h));
    sonT = dhtTamam ? t : NAN;
    sonH = dhtTamam ? h : NAN;

    ekranYaz(t, h, dhtTamam);
    seriYaz(t, h, dhtTamam);
  }
  delay(10);
}
