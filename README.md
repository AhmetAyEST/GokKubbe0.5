# GokKubbe0.5
Warfare Technology of the Future (Geleceğin Savaş Teknolojisi)


# Gök Kubbe — 50 Sensörlü Ultrasonik Tarayıcı (Arduino Uno R3)

Yarım daire / kubbe şeklinde dizilmiş **50 ultrasonik mesafe sensörünü** tek bir **Arduino Uno R3** ve **4 adet CD74HC4067 multiplexer** ile sıralı tarayan, gürültü filtreleyen ve seri port üzerinden raporlayan proje.

> **Not:** Eğitim, sensör dizilimi ve prototipleme amaçlıdır.

## Gerekli Malzemeler
- **Kontrol Kartı:** 1x Arduino Uno R3
- **Sensörler:** 50x HC-SR04 ultrasonik mesafe sensörü
- **Çoklayıcılar:** 4x CD74HC4067 (16 kanallı multiplexer)
- **Güç ve Bağlantı:** Güneş panelleri, şarj modülleri, şarjlı piller, 5V voltaj regülatörleri, geniş breadboard, jumper kablolar ve **ortak GND** hattı
- **İsteğe Bağlı:** Durum LED'i, uyarı çıkışı (`D11`) ve kubbe taşıyıcı iskelet

## Pin Bağlantıları
- `D2, D3, D4, D5` → Multiplexer `S0, S1, S2, S3`
- `D6` → Ortak `TRIG` hattı
- `D7, D8, D9, D10` → Banka 0, 1, 2, 3 `ECHO` hatları
- `D11` → Uyarı çıkışı
- `D13` → Durum LED'i

## Kullanım
1. `gok_kubbe_arduino.ino` dosyasını Arduino IDE ile açın.
2. Kart olarak **Arduino Uno** seçip kodu yükleyin.
3. **Seri Monitör**'ü `115200` baud hızında açın ve `YARDIM` yazarak komutları görüntüleyin.
