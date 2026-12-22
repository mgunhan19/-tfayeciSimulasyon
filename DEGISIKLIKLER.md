# Değişiklik Günlüğü

En yeni kayıt en üstte durur. Her kayıt neyin, nerede ve neden değiştiğini yazar.

## 2026-12-23 (12): Geri bildirim yazıları kalktı, oyun içi ekran yenilendi

Kullanıcı "yangın sıçradı", "koluna girildi", "tahliye başarılı" gibi yazıların kalkmasını istedi. Sonra oyun içi ekran adımına geçildi.

**Kaldırılan yazılar**

- Olan biteni anlatan 40'tan fazla yazı silindi: yangın sıçraması, yangın söndü, kazazede, kapı, şalter, vana, hayvan, kedi, helikopter, hidrant, hortum, duman, balta, termal, fener.
- Kazazede, yangın, hayvan ve panoların üstünde uçan yazılar da gösterilmiyor (`FireSimulationHUD.cpp`, `RemoveAllDebugStrings`).
- Kalanlar: basılacak tuşu söyleyen yazılar, bir işin neden yapılamadığını söyleyen yazılar, can tehlikesi ve yanlış madde uyarıları.

**Yeni ekran (`FireSimulationHUD_InGame.cpp`, yeni dosya)**

- Ana menünün renkleri ve Türkçe harfleri gösteren Roboto yazı tipi kullanılıyor. Boyutlar ekran çözünürlüğüne göre değişiyor.
- Sol üst: süre, yangın ve sivil sayısı, sıradaki iki görev. `TAB` bütün görevleri açar.
- Üst orta: ihbar, yapılacak iş, tehlike ve telsiz. Kutular alt alta dizilir, üst üste binmez.
- Sol alt: sağlık, oksijen, enerji, ısı. Hortum eldeyken su veya köpük, madde ve püskürtme biçimi de görünür.
- Alt orta: yakındaki işin tuşu. Araçta hız, kalan yol, tanklar ve tuşlar.
- Sağ üst: rüzgâr. Termal kamerada sıcaklık skalası.
- Eski çizim işlevleri `FireSimulationHUD.cpp` dosyasından silindi.

**Diğer**

- Görev ve yönlendirme metinleri Türkçe harflerle yazıldı (`MissionPriorityDataAsset.cpp`, `FireMissionManager.cpp`).

Durum: 2026-12-23 00:45 tam derlemesi başarılı (11 ve 12 numaralı işler birlikte). Oyunda denenmedi. Görev sonu ekranları eski görünümde duruyor.

**Git:** Fab ses ve müzik paketleri (`UI_SFX_Free_Pack`, `FPS_Menu_Music_Vol_1`) ve onlardan türetilen `UI/Menu/Sesler` depoya konmaz. Depo herkese açık. Paketler `ASSET_CREDITS.md` içindeki bağlantılardan indirilir.

## 2026-12-23 (11): Orman görevinde oynarken bulunan hatalar

Tam derlemeden sonra Claude oyunu editörde çalıştırdı. Menü, senaryo seçimi, görev başlatma, ipuçları ve termal kamera çalıştı. Varıştan önce 90 saniyede toplam 9 yangın çıktı ve bütün yangınlar yerdeydi.

| Dosya | Hata | Düzeltme |
|---|---|---|
| `Scenarios/WildfireWindController.h`, `.cpp` | Oyuncu varınca yangın sayısı yaklaşık 6 saniyede 9'dan 18'e çıkıyordu, sonra 29 oldu | İki yeni yangın arasında en az 6 saniye var (`MinSecondsBetweenNewFires`) |
| `Scenarios/ForestAnimalActor.cpp` | Hayvanlar ağaç tepesine tırmanıyordu (12,6 metre) | Hayvan bir adımda en fazla 60 cm yukarı çıkar, ağaca tırmanmaz |
| `FireMissionManager.cpp` | Hayvan sayısı 0 kaldığı için hayvan görevi baştan tamam görünüyordu | Görev başlarken hayvanlar sayılıyor |
| `FireMissionManager.cpp` | Ormanda "mobilyaya sıçradı" yazıyordu | "Yeni bir noktaya sıçradı" |
| `FireSimGameInstance.cpp` | Kedi, trafik ve orman ipuçlarında yanlış tuşlar vardı. Apartman hedefinde ilk yardım çantası geçiyordu | Metinler gerçek tuşlara göre yazıldı |

Durum: Derlendi, oyunda denenmedi.

Bilinen: Termal kamera açıkken üst uyarı yazıları üst üste biniyor. Oyun içi ekran tasarımında düzelecek.

## 2026-12-23 (10): Menü hataları ve termal kamera

Belirti: Ana menüde "Attempted to access missing property 'RegisteredScenarios'" ve benzeri hatalar. Senaryo seçimi, ayarlar, sicil ve Göreve Başla çalışmıyordu.

Sebep: C++ kodu Unreal açıkken Live Coding ile derlendi. Bu yöntem yeni sınıf ve yeni değişken eklenince menü Blueprint'ini eski sınıfa bağlı bırakıyor. Kod ve menü dosyası bozuk değil. Ana derleme dosyası da eski kaldı.

| Yer | Değişiklik |
|---|---|
| `DERLE_VE_AC.bat` | Yeni. Unreal kapalıyken projeyi tam derler, başarılıysa projeyi açar. Kayıt: `Saved/Logs/derleme.log` |
| `Content/FireSimulation/Materials/M_PP_FLIR_Thermal` | Termal kamera malzemesi derlenmiyordu, `If` düğümünün üç girişi boştu. Malzemenin içindeki kullanılmayan 0 ve 0,65 değerleri bağlandı. Malzeme derlendi ve kaydedildi |

Kural: C++ değişikliğinden sonra Live Coding (Ctrl+Alt+F11) kullanılmaz. Unreal kapatılır ve `DERLE_VE_AC.bat` çalıştırılır.

Durum: Tam derleme kullanıcıyı bekliyor. Menü düzeltmesi ondan sonra doğrulanacak.

## 2026-12-22 (9): Orman yangını oyuncuyu bekliyor

Değişikliği Claude yaptı.

Neden: Oyuncu daha yataktayken 5 yangın 75 saniyede 29'a çıkıyordu.

| Dosya | Değişiklik |
|---|---|
| `Scenarios/WildfireWindController.h`, `.cpp` | Oyuncu olay yerine varmadan en fazla 4 yeni yangın çıkar (`MaxWildfiresBeforeArrival`). Asıl yayılma oyuncu 30 metreye yaklaşınca başlar (`SpreadUnlockDistanceMeters`). Sonraki üst sınır eskisi gibi 24 |

İki değer de haritadaki `WildfireWindController` aktöründen değiştirilebilir.

Durum: Derlenmedi ve oyunda denenmedi. (8) numaralı kayıtla aynı derlemede girer.

## 2026-12-22 (8): Orman yangını yere indi, su daha uzağa gidiyor

Değişikliği Claude yaptı.

Neden: Oyun, zemin yüksekliğini yukarıdan aşağı ölçüyor ve ağaç tepesini zemin sanıyordu. Ölçümde 75 saniyede çıkan 24 yeni yangının 23'ü 8 ile 13 metre yüksekteydi. Hortum menzili 12,5 metreydi.

| Dosya | Değişiklik |
|---|---|
| `Scenarios/WildfireWindController.h`, `.cpp` | `FindReachableGround`: yalnızca `YanginZemini` etiketli zemini sayar, ağaçları atlar. 3,5 metreden yüksekte (dağ sırtının üstü) yangın çıkmaz. Sınır: `MaxFireHeightCm` |
| `Content/FireSimulation/Levels/Lvl_ForestWildfire` | `Forest_Ground` ve `Forest_MountainRidge` aktörlerine `YanginZemini` etiketi eklendi |
| `FireExtinguisher.cpp` | Alev artık dikey bir sütun sayılıyor: su alevin tepesine değse de söndürüyor. Bütün senaryoları etkiler |
| `FireExtinguisher.cpp`, `FireTruckVehicle.cpp` | Menzil arttı, su ve köpük daha hızlı çıkıyor. 8 bar: 9,6 m yerine 14 m. 12 bar: 12,5 m yerine 18 m. 16 bar: 15,8 m yerine 23 m. Bütün senaryoları etkiler |

Durum: Harita kaydedildi. C++ derlenmedi ve oyunda denenmedi.

Kullanıcı bildirimi: Önceki adımlar (yeni menü, kalıcı kayıt, ipuçları, tuşlar) "tamam" denerek onaylandı.

## 2026-12-22 (7): Görünmeyen ipuçları, çakışan tuşlar, görev sonu

Ana kodu Antigravity (Gemini) yazdı. Claude farkı satır satır kontrol etti, eksikleri kendisi tamamladı.

### İpuçları

Neden: Oyun, ipuçlarını Unreal'ın hata ayıklama yazısıyla gösteriyordu. HUD bu yazıları kapattığı için oyuncu hiçbirini görmüyordu.

| Dosya | Değişiklik |
|---|---|
| `FireHintSubsystem.h`, `FireHintSubsystem.cpp` | Yeni ipucu sistemi |
| `FireSimulationHUD.h`, `FireSimulationHUD.cpp` | `DrawHints`: son 3 ipucunu ekranın alt ortasında, Türkçe harflerle çizer |
| `FireSimulationHUD.cpp` | Şalter, vana ve kazazede için yeni `[E]` ipuçları |
| `TelescopicLadderActor`, `RescueCatActor`, `TrappedVehicleActor`, `ForestAnimalActor`, `WildfireWindController` | Mesajlar yeni sisteme bağlandı |
| `FirefighterCharacter`, `FireTruckVehicle`, `FireExtinguisher`, `FireMissionManager`, `FireActor`, `BreachDoorActor`, `FireStationPole`, `SmokeHazardVolume`, `StructuralDebrisActor`, `CivilianVictim`, `ElectricPanelActor`, `GasValveActor` | Mesajlar yeni sisteme bağlandı. Ekranda zaten başka yerde yazan birkaç mesaj eski haliyle bırakıldı |

Yataktan kalkınca çıkan yazı artık önce kıyafet giymeyi söylüyor.

### Tuşlar

| Tuş | Eskiden | Şimdi |
|---|---|---|
| `B` | Hem su/köpük değiştiriyor hem sesi açıyordu | Yalnızca su/köpük değiştirir |
| `V` | Sesi kısıyordu | Boş |
| `-` / `+` veya PageDown / PageUp | Ses (PageDown ve PageUp yoktu) | Ses kısma ve açma |
| `F` | Merdivene tırmanırken feneri de açıp kapatıyordu | Merdiven yanında yalnızca merdiven için çalışır |
| `E` | Araç 6 m içindeyse her şeyden önce araca bindiriyordu | Önce kaza aracı, kedi, şalter, vana, kazazede. En son araca binme |

### Görev sonu

- Kazanınca Enter veya ESC oyunu kapatmıyor, ana menüye dönüyor.
- Kaybedince ESC ana menüye dönüyor. R veya Enter yeniden başlatıyor.

Durum: Derlenmedi ve oyunda denenmedi.

## 2026-12-22 (6): Kalıcı kayıt ve yeni düğme sesleri

Kayıt kodunu Antigravity (Gemini) yazdı, Claude eski ve yeni dosyaların farkını satır satır kontrol etti. Sesleri Claude değiştirdi.

| Yer | Değişiklik |
|---|---|
| `Source/Simulasyon_game/FireSimSaveGame.h` | Yeni kayıt sınıfı: en iyi puan, en iyi süre, ana ses, grafik kalitesi, fare hassasiyeti |
| `Source/Simulasyon_game/FireSimGameInstance.h` | `Shutdown`, `SaveProgress`, `LoadProgress` eklendi |
| `Source/Simulasyon_game/FireSimGameInstance.cpp` | Oyun açılırken kayıt yüklenir. Görev kazanılınca, ayar değişince ve oyun kapanınca kaydedilir |
| `Content/FireSimulation/UI/Menu/Sesler/` | Dört yeni ses dosyası: üzerine gelme, tıklama, başlatma, çıkış. Kaynak: UI SFX Free Pack |
| `Content/FireSimulation/UI/Menu/WBP_AnaMenu` | 16 düğme yeni sesleri kullanıyor |

Eski üzerine gelme sesi 0,8 saniye süren tiz bir sesti. Yenisi 0,03 saniyelik kısık bir tık. Tıklama sesi kısa ve tok, Göreve Başla daha kalın, Çıkış ayrı bir ses.

Kayıt dosyası: `Saved/SaveGames/ItfaiyeKayit.sav`. Silinirse puanlar ve ayarlar sıfırlanır.

Karar: Oyunda zorluk seçimi olmayacak. Görevler her zaman Normal açılır.

Durum: C++ derlenmedi, kayıt oyunda denenmedi. Sesler kulakla kontrol edilmedi.

Test: Derle, menüde sesi %50 yap, oyunu kapatıp aç. Ses %50 kalmalı.

## 2026-12-22 (5): Oyun adı "İtfaiye Simülasyonu" oldu

| Yer | Değişiklik |
|---|---|
| `Content/FireSimulation/UI/Menu/WBP_AnaMenu` | Başlık "FLAMEGUARD 112" yerine "İTFAİYE SİMÜLASYONU" oldu. Aynı ifadeyi tekrar eden alt başlık boşaltıldı. Yazı boyutu ve satır aralığı ayarlandı |
| `GDD.md` | Doküman başlığı yeni ada göre değişti |

Kullanıcı bu değişiklikle ana menüyü onayladı.

## 2026-12-22 (4): Yeni ana menü (garaj sahnesi)

Değişikliği Claude, açık editörde Unreal MCP ile yaptı. C++ kodu değişmedi, derleme gerekmez.

| Yer | Değişiklik |
|---|---|
| `Content/FireSimulation/Levels/Lvl_MainMenu` | Eski menü dekorları silindi. Garaj binası, itfaiye aracı, lambalar, alevler, kıvılcımlar, tepe lambası ışıkları ve 5 kamera eklendi |
| `Content/FireSimulation/Levels/Yedek/Lvl_MainMenu_Eski` | Eski menü haritasının yedeği |
| `Content/FireSimulation/UI/Menu/WBP_AnaMenu` | Yeni menü arayüzü ve bütün menü mantığı |
| `Content/FireSimulation/UI/Menu/BP_MenuYonetmen` | Sahnedeki aktör. Eski Canvas menüsünü gizler, oyuncu girişini kapatır, yeni arayüzü açar |
| `Content/Fab/Fire_Truck`, `Content/UI_SFX_Free_Pack`, `Content/FPS_Menu_Music_Vol_1` | Fab'dan indirilen ücretsiz paketler. Kaynakları `ASSET_CREDITS.md` içinde |

Eski menü kodu (`FireSimulationHUD_Menu.cpp`) silinmedi, yalnızca ana menü haritasında gizleniyor. `FireTruckVehicle_0` sahnede gizli duruyor, silinmemeli: silinirse oyun modu yeni bir araç oluşturur.

Editörde oynatarak denendi: üç panel açılıyor, senaryo seçimi yazıları değiştiriyor, "Göreve Başla" Orman ve Trafik Kazası haritalarını açtı. Blueprint hatası görülmedi.

Denenmedi: ses düğmeleri, grafik düğmeleri, Çıkış, ok tuşları, müzik ve efektlerin kulakla kontrolü, tam ekran görünüm, kare hızı.

Bilinen eksik: puanlar ve ayarlar oyun kapanınca silinir. Zorluk seçimi yok, görev her zaman Normal açılır.

## 2026-12-22 (3): Eldeki yangın tüpü gizlendi

Değişikliği Antigravity (Gemini) yaptı, Claude farkı kontrol etti.

| Dosya | Satır | Değişiklik |
|---|---|---|
| `Source/Simulasyon_game/FirefighterCharacter.cpp` | 1934 | `SelectTool` artık tüp modelini her durumda gizliyor (`SetVisibility(false)`) |
| `Source/Simulasyon_game/FirefighterCharacter.cpp` | 1942 | Ekran yazısı "YANGIN SÖNDÜRÜCÜ / HORTUM SEÇİLDİ" yerine "HORTUM SEÇİLDİ" oldu |

Neden: GDD 3. bölüm yangın tüpüne izin vermiyor. Hortum çekili değilken araç değiştirmek tüpü görünür yapabiliyordu.

Durum: Derlenmedi ve oyunda denenmedi.

Test: Hortumu çekmeden önce `2`, sonra `1` tuşuna bas. Elde kırmızı tüp görünmemeli.

## 2026-12-22 (2): Antigravity ve Gemini köprüsü

### Eklenen dosyalar

| Dosya | Amaç |
|---|---|
| `Tools/antigravity-mcp/server.mjs` | Claude'un Antigravity CLI (`agy`) üzerinden Gemini modellerine iş vermesini sağlayan yerel MCP sunucusu |
| `Tools/antigravity-mcp/kurulum.mjs` | Kurulumu denetler, Antigravity'ye `unreal-mcp` kaydını ekler, Claude ayar metnini hazırlar |

### Kurallar

- Köprü `--dangerously-skip-permissions` bayrağını kullanmaz. İzin gerektiren riskli işlemler atlanır.
- Varsayılan mod `plan`. Dosya düzenleme için `auto` seçilir.
- Aynı anda tek iş çalışır.

### Kontrol sonucu

Köprü bu bilgisayarda gerçek `agy` ile çalıştı. Model listesi alındı, salt okunur bir tarama işi tamamlandı. Unreal MCP de bağlandı, editörde `Lvl_MainMenu` açıktı.

Tarama işinin sonucu: `FireExtinguisher` sınıfı hortum mantığını taşıyor, silinmemeli. İlk yardım çantası oyundan zaten kaldırılmış. Raporun `FirefighterCharacter.cpp` satır numaraları yanlış çıktı, sonuçlar kodla ayrıca karşılaştırıldı.

### Kurulum durumu

Adımların hepsi tamamlandı. Terminal komutu gerektiren işler köprüde otomatik reddedilir. Bu izin bilerek genişletilmedi.

### Geri alma

Claude ayar dosyasından `antigravity` kaydını çıkar, `Tools/antigravity-mcp` klasörünü sil. Antigravity ayarının yedeği `.gemini/config` klasöründe `.yedek` uzantısıyla durur.

## 2026-12-22: Unreal MCP bağlantısı

### Eklenen dosyalar

| Dosya | Amaç |
|---|---|
| `GDD.md` | Tasarım dokümanı. İşler buna göre yürür |
| `DEGISIKLIKLER.md` | Bu günlük |

### Değiştirilmeyenler

Kod, harita, asset ve `.uproject` dosyası değişmedi. Gerekli eklentiler (`ModelContextProtocol`, `AllToolsets`) zaten açıktı.

### Kontrol sonucu

- 2026-12-21 tarihli editör günlüğüne göre MCP sunucusu `127.0.0.1:8000` adresinde açıldı.
- Otomatik başlatma açık (`bAutoStartServer=True`), adres yolu `/mcp`.
- `mcp-remote` 0.19.0 köprüsü sahte bir sunucuyla denendi ve çalıştı. Gerçek editörle henüz denenmedi.

### Bekleyen adımlar

Not: Bağlantı aynı gün, yukarıdaki kayıtta anlatıldığı gibi kuruldu. Aşağıdaki birinci adım tamamlandı.

Bu kayıt yazıldığında bağlantı kurulmamıştı. `.mcp.json` dosyasının uzaktan yazılması engellendiği için dosya oluşturulmadı.

1. Claude masaüstü uygulamasının ayar dosyasına aşağıdaki `unreal-mcp` kaydı eklenecek. Dosyada başka `mcpServers` kaydı varsa silinmez, yanına eklenir.
2. İsteğe bağlı, Claude Code için: Unreal konsolunda `ModelContextProtocol.GenerateClientConfig ClaudeCode` çalıştırılacak. Komut `.mcp.json` dosyasını proje klasöründe oluşturur.

Birinci adımın kaydı:

```json
{
  "mcpServers": {
    "unreal-mcp": {
      "command": "npx",
      "args": ["-y", "mcp-remote@0.19.0", "http://127.0.0.1:8000/mcp", "--transport", "http-only"]
    }
  }
}
```

### Geri alma

Claude ayar dosyasından `unreal-mcp` kaydını çıkar. `.mcp.json` oluşturulduysa onu da sil.
