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

## Yapılacaklar

- Ölçümleri Supabase'e kaydetmek
- GitHub Pages üzerinde renkli, gece/gündüz temalı web paneli
