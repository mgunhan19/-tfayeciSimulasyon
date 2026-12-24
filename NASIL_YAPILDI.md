# Nasıl Yapıldı?

Bu dosya oyundaki parçaların ne ile ve nasıl yapıldığını anlatır. Ne zaman ne değiştiği `DEGISIKLIKLER.md` içinde, oyunun kuralları `GDD.md` içinde, hazır varlıkların kaynağı `ASSET_CREDITS.md` içindedir.

Son güncelleme: 2026-12-23

## 1. Kullanılan araçlar

| Araç | Ne için kullanıldı |
|---|---|
| Unreal Engine 5.8 | Oyun motoru: haritalar, ışık, fizik, ses, efekt |
| C++ | Oyunun kuralları: yangın, araç, itfaiyeci, görev, puan, oyun içi ekran |
| Blueprint ve UMG | Ana menü ekranı ve menüdeki kamera |
| Niagara | Parçacık efektleri: alev, kıvılcım, su, duman |
| Material Editor | Yüzey ve efekt malzemeleri: duman, yanık izi, termal kamera |
| Unreal MCP | Claude'un açık Unreal'a bağlanıp malzeme, efekt ve menü kurmasını, oyunu çalıştırıp görüntü almasını sağlar |
| Claude | Kodun, efektlerin ve menünün büyük kısmı, hata bulma ve kontrol |
| Antigravity (Gemini) | Kayıt sistemi gibi bazı kod işleri. Sonuçları Claude kontrol etti |
| C ve Python | Duman ve yanık izi resimlerini hesaplayarak üretmek |
| Fab ve Poly Haven | Hazır modeller, sesler ve müzik |
| Git ve GitHub | Projenin sürümlerini saklamak |

## 2. Duman

**Sorun:** Eski duman odada siyah kare gibi göründüğü için kapatılmıştı.

**Nasıl yapıldı:**

1. **Resim üretildi.** `duman_uret.c` programı üç boyutlu bir duman topu hesaplar. Topun biçimi gürültü fonksiyonuyla bozulur, üstten ışık verilir ve 64 anı kaydedilir. `duman_paketle.py` bu 64 kareyi 8x8 düzeninde tek resme dizer. Buna film şeridi (flipbook) denir. Her karenin kenarı tamamen saydamdır, bu yüzden kare görünmez.
2. **Malzeme yapıldı (`M_Duman`).** Resmi oynatır ve ateşin ışığını alır. Duman yere veya duvara değdiği yerde yumuşar, kameraya çok yaklaşınca silinir.
3. **Efekt yapıldı (`NS_Duman`).** Niagara her saniye birkaç duman topu üretir. Toplar yükselir, büyür, döner ve yavaşça kaybolur.
4. **Koda bağlandı (`FireActor.cpp`, `UpdateSmoke`).** Kod saniyede dört kez dumanı ayarlar.

| Durum | Duman |
|---|---|
| Yangın büyük | Daha çok ve daha yoğun |
| Odun yanıyor | Açık gri |
| Plastik veya sıvı yakıt yanıyor | Koyu |
| Su alevle buluşuyor | Beyaz buhar |
| Köz kaldı | İnce ve açık |
| Orman | Rüzgârın yönüne eğilir |
| Kapalı oda | Tavana kadar yükselir, görüşü tamamen kapatmaz |
| Termal kamera açık | Görünmez, arkasındaki yangın ve siviller seçilir |

## 3. Yanık izi

1. **Resim üretildi.** `yanik_uret.py` ortası dolu, kenarı düzensiz bir leke hesaplar. Resmin üç rengi üç ayrı bilgi taşır: kırmızı lekenin biçimi, yeşil kül tonu, mavi kor çatlakları.
2. **Malzeme yapıldı (`M_YanikIzi`).** Bu bir "decal", yani yüzeye yansıtılan resimdir. İki ayarı vardır: `Yanik` izin büyüklüğü, `EmberGlow` korun parlaklığı.
3. **Koda bağlandı (`UpdateScorchAndSmolder`).** Yangın büyüdükçe iz büyür ve hiç küçülmez. Yangın sönünce iz kalır, kor soğudukça parlaklık azalır. Her izin yönü ve boyu farklıdır.

## 4. Yangının davranışı

- Her yangın bir `FireActor` nesnesidir. Şiddeti, yakıtı ve sıcaklığı vardır.
- Yangın dört evreden geçer: başlangıç, büyüme, tam gelişmiş, sönme.
- Yakındaki eşyaları ısıtır. `FlammableComponent` taşıyan bir eşya yeterince ısınınca tutuşur.
- Söndürülünce köz kalır. Köz soğutulmazsa yeniden tutuşabilir.
- Ormanda `WildfireWindController` zemini hücrelere böler. Isı rüzgâr yönündeki hücrelere daha hızlı geçer. Islak zemin yayılmayı yavaşlatır.

## 5. Oyun içi ekran ve görev sonu

- `FireSimulationHUD_InGame.cpp` her karede ekrana kutu, çubuk ve yazı çizer. Hazır resim kullanılmaz.
- Boyutlar ekran çözünürlüğüne göre hesaplanır.
- `[E]` gibi tuşlar metnin içinden bulunur ve sarı kutu olarak çizilir.

## 6. Ana menü

- Harita `Lvl_MainMenu` içinde bir itfaiye garajıdır. Araç modeli Fab'dan alındı.
- Ekran `WBP_AnaMenu`, kamera hareketi `BP_MenuYonetmen` ile yapıldı.
- Puan, süre ve ayarlar `FireSimSaveGame` ile bilgisayara kaydedilir.

## 7. Termal kamera

`M_PP_FLIR_Thermal` malzemesi bütün ekranın rengini değiştirir. Yangınların ve sivillerin yerini kod ekrana işaretler.

### Senaryo modelleri

- Modeller Fab'dan, Unreal içindeki Fab eklentisiyle indirildi. Liste ve lisanslar `ASSET_CREDITS.md` içinde.
- Hayvan, kedi, sivil, otomobil ve helikopteri kod yükler. Paket yoksa eski basit görünüm çıkar.
- Siviller Unreal'ın Manny animasyonlarını kullanır, çünkü kemik adları aynıdır.
- Kedinin tüy şeritleri saydamlık olmadan geldi. Şeritler gizlendi, gövdeye kürk dokusu verildi (`M_KediDeri`).
- Apartman ve komşu binalar 4 metrelik duvar, pencere ve balkon parçalarından kuruldu.
- Fabrikada görünen duvarlar 3 metrelik parçalardır. Eski kutular görünmez çarpışma olarak durur.

### Hareketler ve sesler

- **Hazır hareketler:** Yaralı ve sersem yürüyüş, diz çöküp uzanma, yerden kalkma, eğilerek çalışma ve kapı tekmeleme ücretsiz Fab paketlerinden geldi. Gerçek oyuncuların hareketleri kaydedilerek yapılmışlar.
- **Bizim ürettiklerimiz:** Ekipman giyme, balta savurma ve araçta baygın oturma hiçbir pakette yoktu. Unreal'ın Control Rig aracıyla ellerin ve gövdenin duracağı yerler kare kare verildi, sonra animasyon dosyasına çevrildi.
- **Kazazede geçişleri:** `VictimAnimInstance` iki hareketi harmanlar, böylece duruş aniden değişmez.
- **Sesler:** Siren, istasyon uyarısı, kumaş, fermuar ve toka sesleri Python ile üretildi (`generate_audio_v2.py`).

## 8. Dosyaların yeri

| İçerik | Yer |
|---|---|
| Duman ve yanık izi (Unreal) | `Content/FireSimulation/VFX/DumanYanik/` |
| Duman ve yanık resimlerini üreten programlar | `Tools/duman_yanik/` |
| Oyun kodu | `Source/Simulasyon_game/` |
| Haritalar | `Content/FireSimulation/Levels/` |
| Ana menü | `Content/FireSimulation/UI/Menu/` |

## 9. Kendin değiştirmek istersen

| İstek | Yer |
|---|---|
| Duman daha çok veya az olsun | `FireActor.cpp`, `UpdateSmoke`, `Rate` |
| Duman daha koyu veya açık olsun | Aynı yerde `Color` ve `Alpha` |
| Yanık izi daha büyük olsun | `FireActor.cpp`, `ScorchSize` |
| Yanık izi daha hızlı oluşsun | `FireActor.cpp`, `FInterpConstantTo` içindeki `0.07f` |

Kod değişince Unreal'ı kapat ve `DERLE_VE_AC.bat` dosyasını çalıştır.
