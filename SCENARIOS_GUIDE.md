# FlameGuard 112 — Senaryo Sistemi, 5 Özgün Harita & Yeni Senaryo Ekleme Rehberi

## 1. Tüm Oynanabilir Haritalar (`Content/FireSimulation/Levels/`)

| Harita (`.umap`) | Tür / Ortam | Özel Mekanikler |
|---|---|---|
| **`Lvl_MainMenu.umap`** | Canlı 3D Alacakaranlık İstasyon Meydanı | `FireTruck_Engine1` 3D arka plan, modern sol menü, 5 senaryo kartı, Ayarlar (Grafik/Ses/Kontrol), fade-out yükleme ekranı |
| **`Lvl_ForestWildfire.umap`** (Senaryo A) | Dağ Yamacı & Kızılçam Ormanı, Kamp, Dere | `AWildfireWindController`: rüzgar yönlü yangın yayılımı, dere kenarı su ikmali, helikopter su atma desteği, 2 kampçı kurtarma |
| **`Lvl_CatRescue.umap`** (Senaryo B) | Güneşli Mahalle Bahçesi & Dev Çınar Ağacı | **Yangın yok!** `ATelescopicLadderActor` (merdiven kur/hizala/tırman) + `ARescueCatActor` (korkmuş kediyi sakinleştirip sahibine teslim et) |
| **`Lvl_ApartmentFire.umap`** (Senaryo C) | Yenilenmiş Şehir Sokağı & Apartman Dairesi | İtfaiye merkezi alarmı, kayma borusu, araç sürüşü, elektrik şalteri, gaz vanası, 2 sivil & ilk yardım çantası |
| **`Lvl_TrafficAccident.umap`** (Senaryo D) | Gece 4 Şeritli Otoyol & Sokak Lambaları | `ATrappedVehicleActor`: araç yangını söndürme + `[E]` hidrolik kesici ile sıkışmış kapıyı kesip yaralı sürücüyü kurtarma |
| **`Lvl_ChemicalFactory.umap`** (Senaryo E) | 32m x 22m Çelik Kimyasal Fabrika Hangarı | 16 kimyasal solvent varili, tavan gaz boruları, elektrik panosu, gaz vanası, yoğun duman, 2 fabrika işçisi tahliyesi |

---

## 2. Giriş Sinematiği Akışı (10 sn)
Her senaryo açıldığında `AScenarioIntroDirector` otomatik başlar:
- 3 noktalı sinematik dolly/crane kamera rayı (veya atanmış `ULevelSequence` varlığı)
- El kamerası sallantısı, telsiz ihbarı + siren sesi, 21:9 letterbox senaryo başlığı
- **`Space` / `Enter`** ile anında atlanabilir; bittiğinde kamera oyuncu karakterine yumuşakça geçer, HUD ve süre sayacı otomatik başlar.

---

## 3. Güncel Kontrol Şeması
| Tuş | İşlev |
|---|---|
| **`W / A / S / D`** | Karakter hareketi, İtfaiye Aracı sürüşü, Merdivende yukarı/aşağı tırmanma |
| **`E`** | İtfaiye Aracına Bin / İn • Elektrik Şalteri / Doğalgaz Vanası • Kazazede Taşı • Kediyi Kucağa Al • Hidrolik Kesici (basılı tut) |
| **`R`** | İtfaiye Aracı yanında **Yüksek Basınçlı Yangın Hortumu Çek** • Araçtan uzakta **Hortum Su Vanasını Aç / Kapa** |
| **`Sol Fare Tıkı`** | Yüksek Basınçlı Su Püskürtme (Hortum çekili & vana açıkken) |
| **`K`** | Kedi Kurtarma: **Merdiveni Araçtan İndir / Taşı** → Yeşil Hayalet Önizlemede **Ağaca Sabitle** |
| **`F`** | **Merdivene Tırman / İn** • Fener Aç/Kapa • İtfaiye Borusundan Kayma |
| **`3` / `N`** | Termal Kamera (FLIR) Aç / Kapa |
| **`Ctrl`** | Duman Altında Eğilme |
| **`C` / `H`** | Araç Kamerası Değiştir (Dış / Kokpit) • Siren Aç/Kapa |
| **`Space / Enter`** | 10 sn Giriş Sinematiğini Atla |
| **`TAB`** | Görev Panelini Genişlet / Daralt |

---

## 4. Yeni Bir Senaryo Nasıl Eklenir? (Kısa Rehber)
1. **Harita Oluştur:** `Content/FireSimulation/Levels/` altında yeni bir `.umap` haritası oluştur ve `PlayerStart`, `AFireTruckVehicle`, `AEvacuationZone`, `AFireActor` / `ACivilianVictim` (veya özel görev aktörleri) yerleştir.
2. **DataAsset Oluştur:** Content Browser'da `Content/FireSimulation/Data/` içinde sağ tık → `Miscellaneous → Data Asset → ScenarioDataAsset` seç (`DA_Scenario_YeniSenaryo`).
3. **Ayarları Doldur:** `ScenarioName`, `LocationSubtitle`, `Description`, `TacticalHint`, `LevelPackagePath`, `ObjectiveList`, `DefaultTimeLimitSeconds`, `CamStartLocation / Mid / End / FocusTarget` (veya `IntroSequence`) alanlarını Inspector'dan ayarla.
4. **Kataloğa Kaydet:** `FireSimGameInstance.cpp` içindeki `RefreshScenarioCatalog()` listesine yeni DataAsset yolunu ekle — Ana Menüdeki senaryo listesi, skor rekoru ve giriş sinematiği otomatik olarak çalışır!
