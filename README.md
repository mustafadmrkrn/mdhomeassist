# mdhomeassist

ESP32 ve DHT22 ile ev sıcaklık ve nem ölçer. Değerler 1.54" OLED ekranda gösterilir, ileride veritabanına kaydedilip web panelinde grafik olarak izlenecek.

## Klasörler

- `esp32/olcum/olcum.ino`: ESP32 kodu (Arduino IDE). Yüklemeden önce `WIFI_ADI` ve `WIFI_SIFRE` alanlarını doldur. Wi-Fi şifreni depoya gönderme.
- `kutu/`: 3D baskı için kutu. `govde.stl` ve `kapak.stl` basılacak parçalar, `kutu.py` bunları üreten betik, `onizleme.png` görünüşü.

## Bağlantı

| Parça | Pin | ESP32 |
|---|---|---|
| Ekran | VCC / GND | 3V3 / GND |
| Ekran | SCL / SDA | GPIO22 / GPIO21 |
| DHT22 | + / OUT / − | 3V3 / GPIO4 / GND |

## Kütüphaneler

`U8g2` ve Adafruit `DHT sensor library`. Ekran sürücüsü uyuşmazsa koddaki `SSD1309` yerine `SSD1306` ya da `SH1106` dene.

## Kutu

Dış ölçü 150 × 85 × 44 mm. Ekran ve sensör ölçüleri varsayımdır, baskıdan önce kendi parçalarınla karşılaştır. PLA, 0,2 mm katman, desteksiz.

## Web paneli

`index.html` GitHub Pages ile yayınlanır: https://mustafadmrkrn.github.io/mdhomeassist/

Panel ölçümleri Supabase'teki `olcumler` tablosundan okur: anlık sıcaklık ve nem, 24 saat / 7 gün / 30 gün grafikleri ve son ölçümler. Saate göre gündüz ve gece teması otomatik değişir. ESP32 her 5 dakikada bir ölçümü aynı tabloya yazar.

## MD Schools Garden (sulama cihazlari)

Web panelinde MD Schools Garden sekmesi `sulama_olcum` tablosunu okur ve cihazlari listeler. Ayni sekmeden sulama kontrol edilir:

- **Tamamen durdur**: pompa kapanir, nem sensorune bakilmaz, saatler ve dokunmatik baslatma da calismaz.
- **Sulamayi baslat**: otomatik moda doner, toprak nemine gore sular.
- **Manuel sulama saatleri**: secilen saatte, secilen sure kadar nemden bagimsiz sular.

Komutlar `cihaz_komut` tablosuna `komut_ayarla` fonksiyonuyla ve PIN ile yazilir. PIN'in ozeti `cihaz_pin` tablosunda tutulur, anonim kullanici okuyamaz; 5 yanlis denemeden sonra 5 dakika kilitlenir. ESP32 komutu 10 saniyede bir `komut_al` ile sorgular.

ESP32 kodu: `esp32/sulama/sulama.ino`. Yuklemeden once `WIFI_ADI` ve `WIFI_SIFRE` alanlarini doldur.

## MD Schools Duba (NETA Duba)

Web panelinin üçüncü sekmesi, NETA Duba deniz gözlem istasyonunun canlı panelidir (`duba.js`, `duba.css`). Veriyi Firebase Realtime Database'den okur: anlık değerler (`/duba/son`), dakikalık kayıtlar (`/duba/olcumler`) ve saatlik özetler (`/duba/saatlik`). Hava ve su sıcaklığı, nem, basınç, su berraklığı, su seviyesi, deniz durumu, pusula ve konum gösterilir. 24 saat / 7 gün / 30 gün grafikleri vardır. "Veri raporu al" düğmesi seçilen veriler ve zaman aralığı için PDF rapor, CSV ya da e-posta taslağı üretir.

Duba'nın kendi sitesi ve kodu ayrı depoda, değişmeden çalışır: https://github.com/mustafadmrkrn/bioglowduba (panel: https://mustafadmrkrn.github.io/bioglowduba/). Bu sekme yalnızca okur; Firebase'e yazma anahtarı bu depoda yoktur.

Doğrudan bağlantılar: `#garden` (sulama) ve `#duba`.
