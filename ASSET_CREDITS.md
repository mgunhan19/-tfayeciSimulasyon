# ASSET CREDITS — Simulasyon_game

Bu dosya projede kullanılan tüm ses, VFX ve harici/üretilmiş varlıkların kaynak, lisans ve bağlantı bilgilerini içerir.

## Ses Varlıkları (AŞAMA 0 — 48 kHz 16-bit PCM WAV)

| Varlık Adı | Dosya Yolu | Kaynak | Lisans | Bağlantı / Not |
|---|---|---|---|---|
| Yangın Katmanlı Ses Seti (`Fire_Rumble`, `Fire_Crackle`, `Fire_Loop`, `Fire_Pop`, `Fire_Whoosh`, `Fire_Sizzle`, `Fire_Extinguished`) | `Content/FireSimulation/Audio/` | Proje içi DSP sentez (`generate_audio_48k.py`) | CC0 1.0 Universal (Kamu Malı / Proje Özgün) | [generate_audio_48k.py](Content/FireSimulation/Audio/generate_audio_48k.py) |
| Söndürme & Ekipman Sesleri (`Extinguisher_Spray`, `Hose_Water_Spray`, `Radio_Static`, `SCBA_Breath`) | `Content/FireSimulation/Audio/` | Proje içi DSP sentez (`generate_audio_48k.py`) | CC0 1.0 Universal (Kamu Malı / Proje Özgün) | [generate_audio_48k.py](Content/FireSimulation/Audio/generate_audio_48k.py) |
| Araç & Alarm Sesleri (`Truck_Siren`, `Truck_Engine`, `Ambulance_Siren`, `Station_Alarm`) | `Content/FireSimulation/Audio/` | Proje içi DSP sentez (`generate_audio_48k.py`) | CC0 1.0 Universal (Kamu Malı / Proje Özgün) | [generate_audio_48k.py](Content/FireSimulation/Audio/generate_audio_48k.py) |
| Sivil & Çevresel Olay Sesleri (`Civilian_Cough`, `Civilian_Help`, `Door_Breach`, `Glass_Break`, `Structure_Creak`, `Gas_Explosion`, `Electric_Arc`) | `Content/FireSimulation/Audio/` | Proje içi DSP sentez (`generate_audio_48k.py`) | CC0 1.0 Universal (Kamu Malı / Proje Özgün) | [generate_audio_48k.py](Content/FireSimulation/Audio/generate_audio_48k.py) |

## VFX Varlıkları (AŞAMA 1 — Niagara & Niagara Fluids)

| Varlık Adı | Dosya Yolu | Kaynak | Lisans | Bağlantı / Not |
|---|---|---|---|---|
| `Grid3D_Gas_Fire`, `Grid2D_Gas_SmokeFire` (3D/2D Hacimsel Gaz Yangını) | `/NiagaraFluids/Templates/Gas/` | Unreal Engine 5.8 yerleşik `NiagaraFluids` eklentisi | Unreal Engine EULA (Epic Games yerleşik içerik) | https://www.unrealengine.com/en-US/eula/unreal |
| `NS_Fire_Flame`, `NS_Fire_Sparks`, `NS_Fire_CeilingSmoke` | `Content/FireSimulation/VFX/` | Unreal Engine 5.8 yerleşik Niagara şablonlarından (`Fountain`, `HangingParticulates`) özelleştirildi | Unreal Engine EULA (Epic Games yerleşik içerik) | https://www.unrealengine.com/en-US/eula/unreal |

## Oynanabilir 5 Senaryo & Sahne Varlıkları (`Source/Simulasyon_game/Scenarios/`)

Başlangıçta açılan **Operasyon Senaryosu Seçim Menüsü** (`AFireSimulationHUD::DrawScenarioSelectionMenu`) üzerinden oyuncu 5 senaryodan dilediğini seçip zorluk seviyesiyle (Kolay / Normal / Zor) oynayabilir. Her senaryo kendi dosyasında tanımlıdır ve `FFireScenarioManager` tarafından ilgili sahne assetleri, yangın sınıfları, kazazedeleri ve aydınlatmasıyla kurulur:

| # | Senaryo Adı | Kaynak Dosyaları | Sahneye Eklenen Özel Varlıklar (Asset / Prop) | Odaklar & Kazazedeler |
|---|---|---|---|---|
| 1 | **Mutfak Yağ Yangını (Konut)** | `Scenarios/Scenario_01_KitchenGrease.h/.cpp` | Kızartma istasyonu (`grill`), sarı yanıcı yağ bidonları (`Barrel_Middle`, `Barrel_Upper`), devrilmiş sandalye (`chair`), dış yangın hidrantı (`Hydrant_Body`) | 4 Yangın (Sınıf B & A), 2 Sivil |
| 2 | **Elektrik Pano & Sunucu Odası** | `Scenarios/Scenario_02_ElectricalServerRoom.h/.cpp` | 6 adet koyu metal sunucu & UPS kabini (`bookcaseClosedDoors` + `M_DarkMetal` + durum LED ışıkları), sarı zemin kablo kanalı (`Cube` + `M_HazardYellow`), teknik kontrol masası & monitör (`desk`, `televisionModern`) | 5 Yangın (Sınıf C Elektrik), 2 Sivil |
| 3 | **Doğalgaz Kaçağı & Patlama Riski** | `Scenarios/Scenario_03_GasLeakEmergency.h/.cpp` | Sarı yüksek basınçlı doğalgaz ana boru hattı ve dikey kollektör (`Cylinder` + `M_HazardYellow` / `M_SteelChrome`), LPG/gaz tüpleri (`Extinguisher_Tank`), sokak emniyet bariyer varilleri & uyarı çakarları | 4 Yangın (Gaz Hattı Merkezli), 2 Sivil |
| 4 | **Depo & Atölye Kimyasal Yangını** | `Scenarios/Scenario_04_WarehouseChemical.h/.cpp` | 8 adet kırmızı/sarı kimyasal solvent varili (`Barrel_Lower/Middle/Upper`), lastik istifleri (`carTire` + `M_RubberBlack`), ahşap depo rafları, sarı endüstriyel hidrant (`Hydrant_Body`) | 6 Yangın (Sınıf B Kimyasal & A), 2 Sivil |
| 5 | **Gece Yoğun Duman & Çoklu Kurtarma** | `Scenarios/Scenario_05_NightMultiVictim.h/.cpp` | Zifiri gece atmosferi, 2 yüksek güçlü gece projektör kulesi (`lampRoundFloor`), ek destek ambulansı (`body` + mavi çakar), devrilmiş kapı/masa/sandalye enkazları | 5 Yangın (Tam Gelişmiş), **3 Sivil** |

- **Ortak Senaryo Altyapısı:** `Scenarios/FireScenarioTypes.h`, `Scenarios/FireScenarioManager.h/.cpp`
- **Entegrasyon:** `FireMissionManager.h/.cpp` (`EMissionStatus::SelectingScenario`, `StartSelectedScenario`), `FireSimulationHUD.h/.cpp` (`DrawScenarioSelectionMenu`)

## Yenilenmiş 5 Özgün Ortam, Sinematik & Ana Menü Sistemi (AŞAMA 1–5)

| Bileşen / Harita | Dosya / Paket Yolu | İçerik & Kaynak | Lisans |
|---|---|---|---|
| **Senaryo Altyapısı (`UScenarioDataAsset` & `UFireSimGameInstance`)** | `Source/Simulasyon_game/Scenarios/ScenarioDataAsset.h/.cpp`, `FireSimGameInstance.h/.cpp` | `UPrimaryDataAsset` tabanlı senaryo kataloğu, skor/süre rekorları, grafik/ses ayarları | Proje Özgün |
| **10 sn Giriş Sinematiği (`AScenarioIntroDirector`)** | `Source/Simulasyon_game/Scenarios/ScenarioIntroDirector.h/.cpp` | `ULevelSequencePlayer` + 3 noktalı Bezier dolly/crane kamera rayı, el kamerası sallantısı, telsiz/siren sesi, `Space/Enter` atlama | Proje Özgün |
| **Canlı 3D Ana Menü (`Lvl_MainMenu`)** | `Content/FireSimulation/Levels/Lvl_MainMenu.umap`, `FireSimulationHUD_Menu.cpp` | Alacakaranlık istasyon meydanı, `FireTruck_Engine1`, sol şeffaf menü, 5 senaryo kartı, Ayarlar (Grafik/Ses/Kontrol), fade-out yükleme ekranı | Unreal Engine EULA + Proje Özgün |
| **Senaryo A — Orman Yangını (`Lvl_ForestWildfire`)** | `Content/FireSimulation/Levels/Lvl_ForestWildfire.umap`, `Scenarios/WildfireWindController.h/.cpp` | Dağ yamacı, 30 çam ağacı, kamp alanı, dere su ikmal noktası, rüzgar yönlü yangın yayılımı, helikopter su atma desteği | Unreal Engine EULA + Proje Özgün |
| **Senaryo B — Ağaçtaki Kediyi Kurtarma (`Lvl_CatRescue`)** | `Content/FireSimulation/Levels/Lvl_CatRescue.umap`, `Scenarios/TelescopicLadderActor.h/.cpp`, `RescueCatActor.h/.cpp` | Güneşli mahalle bahçesi, dev çınar ağacı, teleskopik açılır/hizalanır/tırmanılır merdiven, korkmuş kedi davranışı & sahibine teslim | Unreal Engine EULA + Proje Özgün |
| **Senaryo C — Apartman Yangını (`Lvl_ApartmentFire`)** | `Content/FireSimulation/Levels/Lvl_ApartmentFire.umap` | Yenilenmiş şehir sokağı, dış hidrant & araçlar, tam OFPA apartman içi müdahale | Unreal Engine EULA + Proje Özgün |
| **Senaryo D — Trafik Kazası (`Lvl_TrafficAccident`)** | `Content/FireSimulation/Levels/Lvl_TrafficAccident.umap`, `Scenarios/TrappedVehicleActor.h/.cpp` | Gece 4 şeritli otoyol, sokak lambaları, sıkışmış sürücü aracı & hidrolik kesici mekaniği | Unreal Engine EULA + Proje Özgün |
| **Senaryo E — Kimyasal Fabrika (`Lvl_ChemicalFactory`)** | `Content/FireSimulation/Levels/Lvl_ChemicalFactory.umap` | 32m x 22m çelik endüstriyel hangar, 16 kimyasal solvent varili, gaz boru hattı, elektrik & gaz kesme | Unreal Engine EULA + Proje Özgün |

## İndirilen Harici 3D Modeller & Sesler (CC0 1.0 — Ticari Kullanıma Uygun)

| Varlık Adı | Dosya Yolu | Kaynak | Lisans | Bağlantı |
|---|---|---|---|---|
| `fir_tree_01` (Gerçekçi Çam Ağacı — Orman Yangını) | `Content/FireSimulation/ImportedAssets/fir_tree_01/` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/fir_tree_01 |
| `island_tree_01` (Dev Çınar/Geniş Yapraklı Ağaç — Kedi Kurtarma) | `Content/FireSimulation/ImportedAssets/island_tree_01/` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/island_tree_01 |
| `dead_tree_trunk` (Devrilmiş Orman Kütüğü — Orman Yangını) | `Content/FireSimulation/ImportedAssets/dead_tree_trunk/` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/dead_tree_trunk |
| `coast_rocks_01` (Orman Kayaları — Orman Yangını) | `Content/FireSimulation/ImportedAssets/coast_rocks_01/` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/coast_rocks_01 |
| `concrete_cat_statue` (3D Kedi Modeli — Kedi Kurtarma) | `Content/FireSimulation/ImportedAssets/concrete_cat_statue/` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/concrete_cat_statue |
| `concrete_road_barrier` (Beton Otoyol Bariyeri — Trafik Kazası & Sokak) | `Content/FireSimulation/ImportedAssets/concrete_road_barrier/` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/concrete_road_barrier |
| `Barrel_01` (Endüstriyel Kimyasal Varil — Fabrika Yangını) | `Content/FireSimulation/ImportedAssets/Barrel_01/` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/Barrel_01 |
| `fire_hydrant` (Gerçekçi Yangın Hidrantı — Sokak & Ana Menü) | `Content/FireSimulation/ImportedAssets/fire_hydrant/` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/fire_hydrant |
| `hanging_industrial_lamp` (Fabrika Tavan Lambası — Kimyasal Hangar) | `Content/FireSimulation/ImportedAssets/hanging_industrial_lamp/` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/hanging_industrial_lamp |
| `Cat_Meow.wav` (Korkmuş Kedi Miyavlama Sesi — 48 kHz WAV) | `Content/FireSimulation/Audio/Cat_Meow.wav` | Proje içi formant DSP sentez | CC0 1.0 Universal | Proje içi üretim |
| `Foam_Spray.wav` (AFFF Köpük Püskürtme Sesi — 48 kHz WAV) | `Content/FireSimulation/Audio/Foam_Spray.wav` | Proje içi DSP sentez | CC0 1.0 Universal | Proje içi üretim |
| `DryChem_Spray.wav` (Kuru Kimyevi Toz Püskürtme Sesi — 48 kHz WAV) | `Content/FireSimulation/Audio/DryChem_Spray.wav` | Proje içi DSP sentez | CC0 1.0 Universal | Proje içi üretim |
| `Herding_Horn.wav` (Orman Hayvanı Yönlendirme Korna/Sinyal Sesi — 48 kHz WAV) | `Content/FireSimulation/Audio/Herding_Horn.wav` | Proje içi DSP sentez | CC0 1.0 Universal | Proje içi üretim |
| `Animal_Panic.wav` (Orman Hayvanı Panik/Kaçış Sesi — 48 kHz WAV) | `Content/FireSimulation/Audio/Animal_Panic.wav` | Proje içi DSP sentez | CC0 1.0 Universal | Proje içi üretim |
| `Pole_Slide.wav` (İtfaiye İstasyonu Direği Eldiven Sürtünme/Kayma Sesi — 48 kHz WAV) | `Content/FireSimulation/Audio/Pole_Slide.wav` | Proje içi DSP sentez | CC0 1.0 Universal | Proje içi üretim |
| Orman Hayvanları Prosedürel/Eklemli Modelleri (`AForestAnimalActor`: Geyik, Tilki, Tavşan, Kuş) | `Source/Simulasyon_game/Scenarios/ForestAnimalActor.h/.cpp` | UE 5.8 BasicShapes + Dinamik PBR Materyal (Fab iskeletli mesh yuvalarına hazır) | Unreal Engine EULA + Proje Özgün | https://www.unrealengine.com/en-US/eula/unreal |

## Epic Games Fab Ücretsiz Yol & Çevre Paketleri (UE 5.8 Native Asset Packs)

| Paket Adı | İçerik Klasörü | Üretici | Lisans | Fab Bağlantısı | Kullanıldığı Haritalar & Roller |
|---|---|---|---|---|---|
| **Mega Street Props Pack** | `Content/Mega_Street_Props_Pack/` | MeikWModels | Fab Standard (Personal/Professional — Ücretsiz) | https://www.fab.com/listings/ac1948ea-7f82-44f4-ace1-070e578b4e7f | Tüm 6 harita: sokak bariyerleri (`SM_Barrier`), trafik levhaları (`SM_Sign_1/3/4/5`), trafik dubaları (`SM_Pylons`), otobüs durakları (`SM_Bus_stop`), banklar (`SM_Bench`), çöp kutuları (`SM_Trash`), çiçeklikler (`SM_Flower_Pot`), bahçe/fabrika çitleri (`SM_Fence_1/2`), park lambaları (`SM_Lantern_1`), hız tümsekleri (`SM_Speed_Bumber`) |
| **Factory Pack Vol.1** | `Content/Factory_Pack_V1/` | MeikWModels | Fab Standard (Personal/Professional — Ücretsiz) | https://www.fab.com/listings/0c3f584b-98e6-416d-83bf-79a36de579db | Tüm 6 harita: modüler asfalt yol & kaldırım (`SM_street_1`), kavisli cadde/otoyol lambaları (`SM_Lantern`), elektrik direkleri (`SM_Power_Pole`), korucu/güvenlik kulübesi (`SM_small_house`), fabrika bacaları (`SM_chimney`), kimyasal tanklar (`SM_Tank`), konteynerler (`SM__Container`), gaz tüpü rafları (`SM_gas_bottle_packfbx`), paletler (`SM_pallet`), tavan lambaları (`SM_lamp_1`) ve PBR yüzey materyalleri (`MI_Asphalt_2_Inst`, `MI_Concrete_2_Inst`, `MI_Grass_1_Inst`, `MI_Dirt_1_Inst`, `MI_Bick_1_Inst`, `MI_Metal_3_Inst`) |
| **DZ Sample Trees** | `Content/DZ_Assets/` | DropZone Studios | Fab Standard (Personal/Professional — Ücretsiz) | https://www.fab.com/listings/7c95ac5f-246e-42fb-9d2a-4807db87f69d | Tüm dış mekan haritaları: rüzgar animasyonlu kızılçam ağaçları (`SM_Pine_1` — Orman Yangını & Otoyol), meşe ağaçları (`SM_Cork_Oak_1` — Mahalle, Ana Menü, Apartman Sokağı) ve kavak ağaçları (`SM_Columnar_Aspen_1` — Cadde & Bulvarlar) |
| **Modern House Pack Vol.1** | `Content/Modern_House_V1/` | MeikWModels | Fab Standard (Personal/Professional — Ücretsiz) | https://www.fab.com/listings/47ebf30c-a2a8-45f8-b282-7c5f424ced4f | `Lvl_CatRescue` (Senaryo B): eski küp/koni mahalle evlerinin yerine yerleştirilen 10 adet gerçekçi modern mahalle evi (`SM_House_1`) |

## Aşama 1 — Gerçekçi Su/Köpük Fiziği, 3D Hortum, Yüzey Decalleri & Buhar/Köz Varlıkları

| Varlık Adı | Dosya / Paket Yolu | Kaynak | Lisans | Bağlantı / Kullanım |
|---|---|---|---|---|
| `fabric_pattern_05` (Dokuma Kanvas Hortum Normal & Roughness) | `Content/FireSimulation/Textures/Stage1/T_HoseFabric_*` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/fabric_pattern_05 — `M_FireHose_Canvas` (3D SplineMesh fiziksel yangın hortumu) |
| `burned_ground_01` (Yanık Zemin & Kül PBR Seti) | `Content/FireSimulation/Textures/Stage1/T_BurnedGround_*` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/burned_ground_01 — `M_Decal_ScorchEmber` (yangın izi & parlayan kor decali) |
| `metal_plate_02` (Endüstriyel Metal PBR Seti) | `Content/FireSimulation/Textures/Stage1/T_NozzleMetal_*` | Poly Haven | CC0 1.0 Universal | https://polyhaven.com/a/metal_plate_02 — `M_HoseNozzle_Brass` (3D pirinç/alüminyum itfaiye lansı) |
| `SM_HoseSegment`, `SM_FireHoseNozzle` | `Content/FireSimulation/Models/` | Proje Özgün 3D Model | CC0 1.0 Universal | 16 segmentli zemin/köşe temaslı 3D yangın hortumu + elde taşınan/yere bırakılan 3D lans |
| `M_Decal_WetPuddle`, `M_Decal_FoamBlanket`, `M_Decal_ScorchEmber`, `M_Spray_*` | `Content/FireSimulation/Materials/` | Proje Özgün + Poly Haven CC0 | CC0 1.0 Universal | Islak zemin birikintisi, AFFF köpük tabakası, yanık/kor decali ve 3D parabolik sıvı hüzmesi |
| `NS_Water_Spray`, `NS_Foam_Spray`, `NS_DryChem_Spray`, `NS_Water_Splash`, `NS_Steam_Burst`, `NS_Smolder_Ember` | `Content/FireSimulation/VFX/` | Unreal Engine 5.8 yerleşik `Niagara` & `NiagaraFluids` şablonları | Unreal Engine EULA | Basınçlı püskürtme, yüzey sıçraması, sıcak buhar patlaması ve köz dumanı VFX |
| `NS_Backdraft_Blast` & `AStructuralDebrisActor` (Aşama 2) | `Content/FireSimulation/VFX/NS_Backdraft_Blast.uasset`, `Source/Simulasyon_game/StructuralDebrisActor.h/.cpp` | UE 5.8 `NiagaraFluids` (`Grid2D_Gas_Explosion`) + Poly Haven `coast_rocks_01` | Unreal Engine EULA + CC0 1.0 | Kapı ısı testi sonrası Backdraft ters alev patlaması ve düşen/baltayla kırılan tavan kirişi enkazı |
| `PASS_Alarm.wav`, `Heartbeat_Pulse.wav`, `T_SCBA_VisorOverlay`, `T_Visor_Condensation`, `M_PP_FLIR_Thermal` (Aşama 3) | `Content/FireSimulation/Audio/`, `UI/`, `Materials/` | Proje içi 48 kHz DSP sentez & UE 5.8 Post-Process FLIR materyali | CC0 1.0 Universal | NFPA PASS güvenlik alarmı, yüksek nabız kalp atışı, SCBA vizör buğulanması/isi ve gerçek Ironbow FLIR termal kamera |
| `AAITrafficVehicleActor`, 3D Hidrant Besleme Hortumu & Araç Süspansiyon/Pompa Paneli (Aşama 4) | `Source/Simulasyon_game/AITrafficVehicleActor.h/.cpp`, `FireTruckVehicle.h/.cpp` | Proje Özgün C++ + UE 5.8 BasicShapes & `SM_HoseSegment` | Proje Özgün | Sirene sağa çekip yol veren AI trafik araçları, sokak hidrantından 3D besleme hortumu ve 8/12/16 Bar pompa paneli |
| Senaryo Derinleştirmeleri & 112 Olay Sonrası Değerlendirme Raporu — AAR (Aşama 6) | `Scenarios/TrappedVehicleActor.*`, `Scenarios/WildfireWindController.*`, `FireMissionManager.*`, `FireSimulationHUD.*` | Proje Özgün C++ + UE 5.8 Niagara VFX | Proje Özgün | 4 aşamalı trafik kazası protokolü, orman yangını arazi eğimi & 3D Bambi Bucket helikopter, BLEVE varil basınç uyarısı ve 112 AAR raporu |

## Ana Menü Varlıkları (Fab)

| Varlık Adı | Dosya Yolu | Kaynak | Lisans | Bağlantı / Not |
|---|---|---|---|---|
| Fire Truck | `Content/Fab/Fire_Truck/` | CoDeXiTo (Fab) | CC BY | https://www.fab.com/listings/7e74d154-320d-4963-b39a-9b02bc15b7fb Yazar adı oyunda veya jenerikte belirtilmelidir |
| UI SFX Free Pack | `Content/UI_SFX_Free_Pack/` | Skril Studio (Fab) | Lisans türü Fab sayfasında | https://www.fab.com/listings/a6ca37d8-2df5-42ac-905f-377e387b74ef |
| 5 FREE FPS Menu Music Themes | `Content/FPS_Menu_Music_Vol_1/` | juanjo_sound (Fab) | Lisans türü Fab sayfasında | https://www.fab.com/listings/9ddd6c52-b3f0-4351-8659-4f39f4c054bc Yazar adının belirtilmesini istiyor |
