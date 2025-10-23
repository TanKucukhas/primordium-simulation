# 🧬 PRIMORDIUM - Hızlı Başlangıç

## 🚀 Hızlı Başlangıç

```bash
# Projeyi derle
./primordium.sh build

# Simülasyonu başlat
./primordium.sh start

# Durumu kontrol et
./primordium.sh status

# Simülasyonu durdur
./primordium.sh stop
```

## 📋 Komut Listesi

| Komut | Açıklama |
|-------|----------|
| `./primordium.sh start` | Simülasyonu başlat |
| `./primordium.sh stop` | Simülasyonu durdur |
| `./primordium.sh restart` | Simülasyonu yeniden başlat |
| `./primordium.sh status` | Durum ve son logları göster |
| `./primordium.sh build` | Projeyi derle |
| `./primordium.sh clean` | Build dosyalarını temizle |
| `./primordium.sh logs` | Canlı log çıktısını göster |

## 🎮 Simülasyon Kontrolleri

### 🖥️ Pencere Kontrolleri
- **F** veya **F11**: Tam ekran modu
- **ESC**: Simülasyonu kapat
- **X butonu**: Pencereyi kapat

### ⚡ Hız Kontrolleri
- **+** veya **=**: Hızı artır (1.5x)
- **-**: Hızı azalt (÷1.5)
- **1**: Normal hız (1x)
- **2**: 2x hız
- **5**: 5x hız
- **0**: Yavaş hız (0.5x)

### 🛠️ Sistem Kontrolleri
- **Simülasyon Durdurma**: `./primordium.sh stop`
- **Log İzleme**: `./primordium.sh logs`

## 📊 Görsel Özellikler

### 🌍 Simülasyon Alanı
- **Mavi Alanlar**: Su/besin açısından zengin bölgeler
- **Yeşil/Kırmızı Noktalar**: Dijital organizmalar
- **Renk Kodlaması**: Organizmaların genom özelliklerine göre

### 📈 HUD (Heads-Up Display)
Sol üst köşede renkli çubuklar ile istatistikler:
- **Yeşil Çubuk**: Hız çarpanı (uzunluk = hız)
- **Mavi Çubuk**: Agent sayısı (uzunluk = popülasyon)
- **Sarı Çubuk**: Ortalama enerji (uzunluk = enerji seviyesi)
- **Kırmızı Çubuk**: Simülasyon ilerlemesi (her 1000 tick'te sıfırlanır)

**Renkli Etiketler:**
- 🟢 Yeşil kare: Hız göstergesi
- 🔵 Mavi kare: Agent sayısı
- 🟡 Sarı kare: Enerji seviyesi
- 🔴 Kırmızı kare: Tick ilerlemesi

## 🔧 Sorun Giderme

### Simülasyon Çok Hızlı Çoğalıyor
```bash
./primordium.sh stop
# main.cpp dosyasında üreme koşullarını düzenleyin
./primordium.sh build
./primordium.sh start
```

### Pencere Görünmüyor
- SDL2 kurulu olduğundan emin olun: `brew install sdl2 sdl2_image`
- Simülasyon arka planda çalışıyor olabilir, `./primordium.sh status` ile kontrol edin

### Build Hatası
```bash
./primordium.sh clean
./primordium.sh build
```

## 📁 Dosya Yapısı

```
primordium/
├── primordium.sh          # Yönetim scripti
├── src/                   # Kaynak kodlar
├── data/rules.prm         # Kural dosyası
├── build/                 # Derlenmiş dosyalar
├── primordium.log         # Log dosyası
└── primordium.pid         # Process ID dosyası
```

## 🎯 Özellikler

- ✅ **Dijital Yaşam Simülasyonu** - 10 başlangıç organizması
- ✅ **Evrimsel Sistem** - Mutasyon ve üreme
- ✅ **SDL2 Görselleştirme** - Renkli tile'lar ve agent'lar
- ✅ **DSL Kural Motoru** - Sıcak yükleme ile kural değişiklikleri
- ✅ **Kaydetme/Yükleme** - JSON tabanlı durum kaydetme
- ✅ **Yönetim Scripti** - Kolay start/stop/restart

## 🧬 Simülasyon Parametreleri

- **Dünya Boyutu**: 128x128 tile
- **Başlangıç Popülasyonu**: 10 organizma
- **Simülasyon Hızı**: 2 tick/saniye
- **Üreme Koşulları**: Enerji > 0.95, Yaş > 500 tick
- **Besin Tüketimi**: Çok yavaş (0.001 birim/tick)

---

**"From a single pond, existence begins."** 🌊
