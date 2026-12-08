{\rtf1\ansi\ansicpg1254\cocoartf2870
\cocoatextscaling0\cocoaplatform0{\fonttbl\f0\fswiss\fcharset0 Helvetica;}
{\colortbl;\red255\green255\blue255;}
{\*\expandedcolortbl;;}
\paperw11900\paperh16840\margl1440\margr1440\vieww11520\viewh8400\viewkind0
\pard\tx720\tx1440\tx2160\tx2880\tx3600\tx4320\tx5040\tx5760\tx6480\tx7200\tx7920\tx8640\pardirnatural\partightenfactor0

\f0\fs24 \cf0 /*\
 * PROJE: GOK KUBBE - 50 Ultrasonik Sensor Tarayici (Klasik Arduino Stili)\
 * KART : Arduino Uno R3\
 * MODUL: 4 adet CD74HC4067 (16 kanalli multiplexer) + 50 adet HC-SR04\
 * NOT  : Egitim ve prototipleme amaclidir.\
 */\
\
// ---------------------------------------------------------\
// GENEL AYARLAR VE PIN TANIMLARI\
// ---------------------------------------------------------\
#define SENSOR_SAYISI 50\
#define BANKA_SAYISI 4\
#define KANAL_SAYISI 16\
#define FILTRE_BOYUTU 5\
#define SEKTOR_SAYISI 5\
\
// Ortak 4-bit kanal secim pinleri (S0 - S3)\
int muxS0 = 2;\
int muxS1 = 3;\
int muxS2 = 4;\
int muxS3 = 5;\
\
// Ortak tetikleme pini ve banka ECHO pinleri\
int ortakTrigPin = 6;\
int bankaEchoPin[BANKA_SAYISI] = \{7, 8, 9, 10\};\
\
// Durum ve uyari pinleri\
int durumLedPin = 13;\
int uyariPin = 11;\
\
// Sistem ayarlari\
int esikMesafeCm = 120;\
int taramaBeklemeMs = 15;\
unsigned long telemetriAraligiMs = 300;\
int filtreModu = 3; // 0: Ham, 1: Medyan, 2: Ortalama, 3: Karisik (Medyan + Ortalama)\
bool taramaAktif = true;\
bool logYazdir = true;\
\
// Sensor verileri\
int sensorBanka[SENSOR_SAYISI];\
int sensorKanal[SENSOR_SAYISI];\
int sensorSektor[SENSOR_SAYISI];\
int sensorAci[SENSOR_SAYISI];\
\
int hamMesafe[SENSOR_SAYISI];\
int filtreliMesafe[SENSOR_SAYISI];\
int referansMesafe[SENSOR_SAYISI];\
\
int gecmisVeri[SENSOR_SAYISI][FILTRE_BOYUTU];\
int gecmisIndeks[SENSOR_SAYISI];\
int gecmisAdet[SENSOR_SAYISI];\
\
bool sensorAktif[SENSOR_SAYISI];\
bool sensorAlarm[SENSOR_SAYISI];\
long sensorOkumaSayisi[SENSOR_SAYISI];\
long sensorHataSayisi[SENSOR_SAYISI];\
\
// Sektor verileri\
int sektorMinMesafe[SEKTOR_SAYISI];\
int sektorAlarmSayisi[SEKTOR_SAYISI];\
\
// Zamanlayici ve sayaclar\
int siradakiSensor = 0;\
long turSayisi = 0;\
long toplamAlarm = 0;\
unsigned long sonTelemetriZamani = 0;\
String gelenKomut = "";\
\
// ---------------------------------------------------------\
// MULTIPLEXER KANAL SECME FONKSIYONU\
// ---------------------------------------------------------\
void kanalSec(int kanal) \{\
  int k = kanal % KANAL_SAYISI;\
\
  if (k & 1) digitalWrite(muxS0, HIGH); else digitalWrite(muxS0, LOW);\
  if (k & 2) digitalWrite(muxS1, HIGH); else digitalWrite(muxS1, LOW);\
  if (k & 4) digitalWrite(muxS2, HIGH); else digitalWrite(muxS2, LOW);\
  if (k & 8) digitalWrite(muxS3, HIGH); else digitalWrite(muxS3, LOW);\
\
  delayMicroseconds(15);\
\}\
\
// ---------------------------------------------------------\
// TEK ULTRASONIK SENSORDEN MESAFE OKUMA\
// ---------------------------------------------------------\
int mesafeOlcCm(int echoPin) \{\
  digitalWrite(ortakTrigPin, LOW);\
  delayMicroseconds(2);\
  digitalWrite(ortakTrigPin, HIGH);\
  delayMicroseconds(10);\
  digitalWrite(ortakTrigPin, LOW);\
\
  long sureMikrosn = pulseIn(echoPin, HIGH, 25000);\
  if (sureMikrosn == 0) \{\
    return -1; // Yanki gelmedi / zaman asimi\
  \}\
\
  int mesafeCm = (sureMikrosn * 0.0343) / 2;\
  if (mesafeCm < 2 || mesafeCm > 400) \{\
    return -1;\
  \}\
\
  return mesafeCm;\
\}\
\
// ---------------------------------------------------------\
// FILTRELEME FONKSIYONLARI (MEDYAN VE ORTALAMA)\
// ---------------------------------------------------------\
void gecmiseEkle(int sId, int deger) \{\
  int idx = gecmisIndeks[sId];\
  gecmisVeri[sId][idx] = deger;\
  gecmisIndeks[sId] = (idx + 1) % FILTRE_BOYUTU;\
\
  if (gecmisAdet[sId] < FILTRE_BOYUTU) \{\
    gecmisAdet[sId]++;\
  \}\
\}\
\
int medyanHesapla(int sId) \{\
  int adet = gecmisAdet[sId];\
  if (adet == 0) return -1;\
\
  int dizi[FILTRE_BOYUTU];\
  for (int i = 0; i < adet; i++) \{\
    dizi[i] = gecmisVeri[sId][i];\
  \}\
\
  // Basit siralama\
  for (int i = 0; i < adet; i++) \{\
    for (int j = i + 1; j < adet; j++) \{\
      if (dizi[j] < dizi[i]) \{\
        int gecici = dizi[i];\
        dizi[i] = dizi[j];\
        dizi[j] = gecici;\
      \}\
    \}\
  \}\
\
  return dizi[adet / 2];\
\}\
\
int ortalamaHesapla(int sId) \{\
  int adet = gecmisAdet[sId];\
  if (adet == 0) return -1;\
\
  long toplam = 0;\
  for (int i = 0; i < adet; i++) \{\
    toplam = toplam + gecmisVeri[sId][i];\
  \}\
\
  return toplam / adet;\
\}\
\
int filtreUygula(int sId, int yeniDeger) \{\
  if (yeniDeger < 0) \{\
    return -1;\
  \}\
\
  gecmiseEkle(sId, yeniDeger);\
\
  if (filtreModu == 0) \{\
    return yeniDeger;\
  \} else if (filtreModu == 1) \{\
    return medyanHesapla(sId);\
  \} else if (filtreModu == 2) \{\
    return ortalamaHesapla(sId);\
  \} else \{\
    int med = medyanHesapla(sId);\
    int ort = ortalamaHesapla(sId);\
    return (med * 0.6) + (ort * 0.4);\
  \}\
\}\
\
// ---------------------------------------------------------\
// BASLANGIC AYARLARI VE SENSOR HAZIRLIK\
// ---------------------------------------------------------\
void pinleriHazirla() \{\
  pinMode(muxS0, OUTPUT);\
  pinMode(muxS1, OUTPUT);\
  pinMode(muxS2, OUTPUT);\
  pinMode(muxS3, OUTPUT);\
\
  pinMode(ortakTrigPin, OUTPUT);\
  digitalWrite(ortakTrigPin, LOW);\
\
  for (int b = 0; b < BANKA_SAYISI; b++) \{\
    pinMode(bankaEchoPin[b], INPUT);\
  \}\
\
  pinMode(durumLedPin, OUTPUT);\
  pinMode(uyariPin, OUTPUT);\
\
  digitalWrite(durumLedPin, LOW);\
  digitalWrite(uyariPin, LOW);\
\}\
\
void sensorleriHazirla() \{\
  for (int i = 0; i < SENSOR_SAYISI; i++) \{\
    sensorBanka[i] = i / KANAL_SAYISI;\
    sensorKanal[i] = i % KANAL_SAYISI;\
    sensorSektor[i] = i / (SENSOR_SAYISI / SEKTOR_SAYISI);\
    if (sensorSektor[i] >= SEKTOR_SAYISI) \{\
      sensorSektor[i] = SEKTOR_SAYISI - 1;\
    \}\
\
    // Yarim daire / kubbe acisi (15 derece - 165 derece)\
    sensorAci[i] = 15 + ((i * 150) / (SENSOR_SAYISI - 1));\
\
    hamMesafe[i] = -1;\
    filtreliMesafe[i] = -1;\
    referansMesafe[i] = 0;\
\
    gecmisIndeks[i] = 0;\
    gecmisAdet[i] = 0;\
\
    for (int k = 0; k < FILTRE_BOYUTU; k++) \{\
      gecmisVeri[i][k] = 0;\
    \}\
\
    sensorAktif[i] = true;\
    sensorAlarm[i] = false;\
    sensorOkumaSayisi[i] = 0;\
    sensorHataSayisi[i] = 0;\
  \}\
\}\
\
// ---------------------------------------------------------\
// KALIBRASYON VE SEKTOR ANALIZI\
// ---------------------------------------------------------\
void ortamKalibrasyonuYap() \{\
  Serial.println("Kalibrasyon basladi...");\
  for (int i = 0; i < SENSOR_SAYISI; i++) \{\
    if (!sensorAktif[i]) continue;\
\
    kanalSec(sensorKanal[i]);\
    int echoPin = bankaEchoPin[sensorBanka[i]];\
\
    long toplam = 0;\
    int gecerli = 0;\
\
    for (int t = 0; t < 3; t++) \{\
      int olcum = mesafeOlcCm(echoPin);\
      if (olcum > 0) \{\
        toplam = toplam + olcum;\
        gecerli++;\
      \}\
      delay(12);\
    \}\
\
    if (gecerli > 0) \{\
      referansMesafe[i] = toplam / gecerli;\
    \}\
  \}\
  Serial.println("Kalibrasyon tamamlandi.");\
\}\
\
void sektorleriGuncelle() \{\
  for (int s = 0; s < SEKTOR_SAYISI; s++) \{\
    sektorMinMesafe[s] = 9999;\
    sektorAlarmSayisi[s] = 0;\
  \}\
\
  for (int i = 0; i < SENSOR_SAYISI; i++) \{\
    if (!sensorAktif[i]) continue;\
\
    int s = sensorSektor[i];\
    if (sensorAlarm[i]) \{\
      sektorAlarmSayisi[s]++;\
    \}\
\
    if (filtreliMesafe[i] > 0 && filtreliMesafe[i] < sektorMinMesafe[s]) \{\
      sektorMinMesafe[s] = filtreliMesafe[i];\
    \}\
  \}\
\
  for (int s = 0; s < SEKTOR_SAYISI; s++) \{\
    if (sektorMinMesafe[s] == 9999) \{\
      sektorMinMesafe[s] = 0;\
    \}\
  \}\
\}\
\
void uyariCikislariniGuncelle() \{\
  bool herhangiAlarm = false;\
  for (int i = 0; i < SENSOR_SAYISI; i++) \{\
    if (sensorAlarm[i]) \{\
      herhangiAlarm = true;\
      break;\
    \}\
  \}\
\
  if (herhangiAlarm) \{\
    digitalWrite(durumLedPin, HIGH);\
    digitalWrite(uyariPin, HIGH);\
  \} else \{\
    digitalWrite(durumLedPin, LOW);\
    digitalWrite(uyariPin, LOW);\
  \}\
\}\
\
// ---------------------------------------------------------\
// TEK SENSOR TARA VE DEGERLENDIR\
// ---------------------------------------------------------\
void tekSensorTara(int sId) \{\
  if (sId < 0 || sId >= SENSOR_SAYISI) return;\
  if (!sensorAktif[sId]) \{\
    sensorAlarm[sId] = false;\
    return;\
  \}\
\
  sensorOkumaSayisi[sId]++;\
  kanalSec(sensorKanal[sId]);\
  int echoPin = bankaEchoPin[sensorBanka[sId]];\
\
  int ham = mesafeOlcCm(echoPin);\
  hamMesafe[sId] = ham;\
\
  if (ham < 0) \{\
    sensorHataSayisi[sId]++;\
    sensorAlarm[sId] = false;\
    return;\
  \}\
\
  int filt = filtreUygula(sId, ham);\
  filtreliMesafe[sId] = filt;\
\
  if (referansMesafe[sId] == 0) \{\
    referansMesafe[sId] = filt;\
  \}\
\
  if (filt > 0 && filt <= esikMesafeCm) \{\
    sensorAlarm[sId] = true;\
    toplamAlarm++;\
\
    if (logYazdir) \{\
      Serial.print("ALARM | Sensor #");\
      Serial.print(sId);\
      Serial.print(" | Sektor ");\
      Serial.print(sensorSektor[sId]);\
      Serial.print(" | Aci ");\
      Serial.print(sensorAci[sId]);\
      Serial.print(" deg | Mesafe: ");\
      Serial.print(filt);\
      Serial.println(" cm");\
    \}\
  \} else \{\
    sensorAlarm[sId] = false;\
  \}\
\}\
\
// ---------------------------------------------------------\
// DURUM RAPORU VE TESHIS\
// ---------------------------------------------------------\
void durumRaporuYazdir() \{\
  sektorleriGuncelle();\
  uyariCikislariniGuncelle();\
\
  Serial.print("DURUM | Tur: ");\
  Serial.print(turSayisi);\
  Serial.print(" | Esik: ");\
  Serial.print(esikMesafeCm);\
  Serial.print("cm | Alarm: ");\
  Serial.print(toplamAlarm);\
  Serial.print(" | Sektorler: ");\
\
  for (int s = 0; s < SEKTOR_SAYISI; s++) \{\
    Serial.print("S");\
    Serial.print(s);\
    Serial.print("[min:");\
    Serial.print(sektorMinMesafe[s]);\
    Serial.print("cm,a:");\
    Serial.print(sektorAlarmSayisi[s]);\
    Serial.print("] ");\
  \}\
  Serial.println();\
\}\
\
void teshisRaporuYazdir() \{\
  Serial.println("--- TESHIS RAPORU ---");\
  int saglam = 0;\
  int sorunlu = 0;\
\
  for (int i = 0; i < SENSOR_SAYISI; i++) \{\
    if (!sensorAktif[i]) continue;\
    if (sensorOkumaSayisi[i] > 0 && sensorHataSayisi[i] < sensorOkumaSayisi[i]) \{\
      saglam++;\
    \} else \{\
      sorunlu++;\
      Serial.print("Sorunlu Sensor #");\
      Serial.print(i);\
      Serial.print(" (Banka ");\
      Serial.print(sensorBanka[i]);\
      Serial.print(", Kanal ");\
      Serial.print(sensorKanal[i]);\
      Serial.println(")");\
    \}\
  \}\
\
  Serial.print("Saglam sensor: ");\
  Serial.print(saglam);\
  Serial.print(" | Sorunlu sensor: ");\
  Serial.println(sorunlu);\
  Serial.println("---------------------");\
\}\
\
void sensorDetayYazdir(int sId) \{\
  if (sId < 0 || sId >= SENSOR_SAYISI) \{\
    Serial.println("Gecersiz sensor ID (0-49).");\
    return;\
  \}\
\
  Serial.print("Sensor #");\
  Serial.print(sId);\
  Serial.print(" | Banka: ");\
  Serial.print(sensorBanka[sId]);\
  Serial.print(" | Kanal: ");\
  Serial.print(sensorKanal[sId]);\
  Serial.print(" | Sektor: ");\
  Serial.print(sensorSektor[sId]);\
  Serial.print(" | Aci: ");\
  Serial.print(sensorAci[sId]);\
  Serial.print(" | Ham: ");\
  Serial.print(hamMesafe[sId]);\
  Serial.print(" | Filtreli: ");\
  Serial.print(filtreliMesafe[sId]);\
  Serial.print(" | Referans: ");\
  Serial.print(referansMesafe[sId]);\
  Serial.print(" | Hata: ");\
  Serial.println(sensorHataSayisi[sId]);\
\}\
\
// ---------------------------------------------------------\
// SERI PORT KOMUTLARI\
// ---------------------------------------------------------\
void komutMenusuYazdir() \{\
  Serial.println("=== GOK KUBBE KOMUTLAR ===");\
  Serial.println("YARDIM       - Komutlari listeler");\
  Serial.println("DURUM        - Sektor ozetini yazar");\
  Serial.println("TESHIS       - Sensor kontrol raporu verir");\
  Serial.println("KALIBRE      - Referans mesafe olcer");\
  Serial.println("DUR          - Taramayi durdurur");\
  Serial.println("BASLAT       - Taramayi baslatir");\
  Serial.println("ESIK <cm>    - Esik mesafeyi ayarlar (orn: ESIK 80)");\
  Serial.println("FILTRE <0-3> - 0:Ham 1:Medyan 2:Ort 3:Karisik");\
  Serial.println("SENSOR <0-49>- Tek sensor detayi");\
  Serial.println("AC_KAPA <0-49>- Sensoru acip kapatir");\
  Serial.println("===========================");\
\}\
\
void komutIsle(String satir) \{\
  satir.trim();\
  if (satir.length() == 0) return;\
  satir.toUpperCase();\
\
  if (satir == "YARDIM") \{\
    komutMenusuYazdir();\
  \} else if (satir == "DURUM") \{\
    durumRaporuYazdir();\
  \} else if (satir == "TESHIS") \{\
    teshisRaporuYazdir();\
  \} else if (satir == "KALIBRE") \{\
    ortamKalibrasyonuYap();\
  \} else if (satir == "DUR") \{\
    taramaAktif = false;\
    Serial.println("Tarama durduruldu.");\
  \} else if (satir == "BASLAT") \{\
    taramaAktif = true;\
    Serial.println("Tarama baslatildi.");\
  \} else if (satir.startsWith("ESIK ")) \{\
    int yeniEsik = satir.substring(5).toInt();\
    if (yeniEsik >= 2 && yeniEsik <= 400) \{\
      esikMesafeCm = yeniEsik;\
      Serial.print("Yeni esik: ");\
      Serial.print(esikMesafeCm);\
      Serial.println(" cm");\
    \} else \{\
      Serial.println("Esik 2-400 cm arasinda olmali.");\
    \}\
  \} else if (satir.startsWith("FILTRE ")) \{\
    int f = satir.substring(7).toInt();\
    if (f >= 0 && f <= 3) \{\
      filtreModu = f;\
      Serial.print("Yeni filtre modu: ");\
      Serial.println(filtreModu);\
    \} else \{\
      Serial.println("Filtre modu 0-3 arasinda olmali.");\
    \}\
  \} else if (satir.startsWith("SENSOR ")) \{\
    int sId = satir.substring(7).toInt();\
    sensorDetayYazdir(sId);\
  \} else if (satir.startsWith("AC_KAPA ")) \{\
    int sId = satir.substring(8).toInt();\
    if (sId >= 0 && sId < SENSOR_SAYISI) \{\
      sensorAktif[sId] = !sensorAktif[sId];\
      Serial.print("Sensor #");\
      Serial.print(sId);\
      Serial.println(sensorAktif[sId] ? " AKTIF" : " KAPALI");\
    \} else \{\
      Serial.println("Gecersiz sensor ID.");\
    \}\
  \} else \{\
    Serial.print("Bilinmeyen komut: ");\
    Serial.println(satir);\
  \}\
\}\
\
void seriPortDinle() \{\
  while (Serial.available() > 0) \{\
    char c = Serial.read();\
    if (c == '\\n' || c == '\\r') \{\
      if (gelenKomut.length() > 0) \{\
        komutIsle(gelenKomut);\
        gelenKomut = "";\
      \}\
    \} else \{\
      gelenKomut += c;\
    \}\
  \}\
\}\
\
// ---------------------------------------------------------\
// SETUP VE LOOP\
// ---------------------------------------------------------\
void setup() \{\
  Serial.begin(115200);\
  pinleriHazirla();\
  sensorleriHazirla();\
\
  Serial.println("GOK KUBBE 50-SENSOR SISTEMI HAZIR");\
  komutMenusuYazdir();\
  sonTelemetriZamani = millis();\
\}\
\
void loop() \{\
  seriPortDinle();\
\
  if (taramaAktif) \{\
    tekSensorTara(siradakiSensor);\
    siradakiSensor++;\
\
    if (siradakiSensor >= SENSOR_SAYISI) \{\
      siradakiSensor = 0;\
      turSayisi++;\
      sektorleriGuncelle();\
    \}\
\
    delay(taramaBeklemeMs);\
  \}\
\
  unsigned long simdi = millis();\
  if (simdi - sonTelemetriZamani >= telemetriAraligiMs) \{\
    sonTelemetriZamani = simdi;\
    if (taramaAktif) \{\
      durumRaporuYazdir();\
    \}\
  \}\
\}\
}