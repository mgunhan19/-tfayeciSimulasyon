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
| UI SFX Free Pack | Paket 2026-12-24 tarihinde silindi. Ondan türetilen sesler `Content/FireSimulation/UI/Menu/Sesler/` içinde | Skril Studio (Fab) | Lisans türü Fab sayfasında | https://www.fab.com/listings/a6ca37d8-2df5-42ac-905f-377e387b74ef |
| 5 FREE FPS Menu Music Themes | `Content/FPS_Menu_Music_Vol_1/` | juanjo_sound (Fab) | Lisans türü Fab sayfasında | https://www.fab.com/listings/9ddd6c52-b3f0-4351-8659-4f39f4c054bc Yazar adının belirtilmesini istiyor |

## Senaryo Modelleri (Fab, 2026-12-23)

Kişisel lisansla ücretsiz indirildi. CC BY olanlarda yazar adı oyunda veya jenerikte belirtilmelidir.

| Varlık Adı | Dosya Yolu | Yazar | Lisans | Bağlantı |
|---|---|---|---|---|
| Animal Variety Pack | `Content/AnimalVarietyPack/` | PROTOFACTOR INC | Fab Standard | https://www.fab.com/listings/2dd7964c-a601-4264-a53d-465dcae1644c |
| Vehicle Variety Pack | `Content/VehicleVarietyPack/` | Switchboard Studios | Fab Standard | https://www.fab.com/listings/dc1ada50-2523-44b1-b0e2-a72d14076fb4 |
| Modern Camping Tent | `Content/modern_camping_tent/` | Guy in a Poncho | Fab Standard | https://www.fab.com/listings/4c8f679e-7900-44d3-aa6e-73f370838052 |
| Modular Courtyard 1.0 | `Content/ModularCourtyard/` (`StarterContent` ile) | Dan4eZ | Fab Standard | https://www.fab.com/listings/ecd3dc8a-5888-4421-91b5-a18390ed4828 |
| Modular Old Power Plant | `Content/AbandonedPowerPlant/` | Nimikko | Fab Standard, yalnızca Personal sürümü ücretsiz | https://www.fab.com/listings/006c8ac4-81fa-4835-819c-b080f37e14ef |
| temperate Vegetation: Ground Foliage | `Content/PN_GroundFoliage/` | Project Nature | Fab Standard | https://www.fab.com/listings/4c5226fa-0dd0-4ab1-b49a-523b72ef4107 |
| Survival Character | `Content/Survival_Character/` | Arberry | Fab Standard | https://www.fab.com/listings/11d20d01-b764-4936-8163-cb20d05c369e |
| Modern Female Character | `Content/civilian_girl/` | Alpen wolf | Fab Standard | https://www.fab.com/listings/468f4d31-a500-430d-b832-736cc9896aa2 |
| AgustaWestland AW101 Animated | `Content/Fab/AgustaWestland_AW101_Animated/` | Max3d | Fab Standard | https://www.fab.com/listings/d3e0cd27-0115-4b16-8b13-bf56ce05292a |
| Cat long haired | `Content/Fab/Cat_long_haired/` | Sean4297 | CC BY | https://www.fab.com/listings/b3513111-6dc1-4345-9706-201c8f37b832 |
| Firefighter Helmet | `Content/Fab/Firefighter_Helmet/` | Gabriel Farias | CC BY | https://www.fab.com/listings/043508a3-ce36-4d29-a9a5-10522b95bbee |
| Huge Nordic Coastal Cliff, Forest Rocky Ground | `Content/Fab/Megascans/` | Quixel Megascans | Fab Standard | https://www.fab.com/listings/b8f36286-30a9-4ed9-a770-bf27023505c1 , https://www.fab.com/listings/976486ee-3be9-4c78-8599-e6a5104423f6 |

## Animasyonlar ve Balta (Fab, 2026-12-23)

Kişisel lisansla ücretsiz indirildi.

| Varlık Adı | Dosya Yolu | Yazar | Lisans | Bağlantı |
|---|---|---|---|---|
| MC Sample Animation Pack | `Content/MC_Sample/` | MoCap Central | Fab Standard | https://www.fab.com/listings/fba58a40-dc18-475a-b726-b04345f39697 |
| Free Interaction Animation | `Content/Free_Interaction_Animation/` | voxel vision | Fab Standard | https://www.fab.com/listings/db51ee37-e209-4834-a7f5-7e71c14011ad |
| Firefighter wood axe | `Content/Fab/Firefighter_wood_axe/` | Wikiti | Fab Standard, yalnızca Personal sürümü ücretsiz | https://www.fab.com/listings/496376f9-ede5-41ad-8fc1-2d4d5236da97 |

Proje içinde üretilenler: `Content/FireSimulation/Animations/` (Control Rig ile), `Truck_Siren.wav`, `Station_Alarm.wav` ve `Gear_*.wav` (`generate_audio_v2.py` ile).

## Ambulans ve Sedye (Fab, 2026-12-24)

Kişisel lisansla ücretsiz indirildi. CC BY olanda yazar adı oyunda veya jenerikte belirtilmelidir.

| Varlık Adı | Dosya Yolu | Yazar | Lisans | Bağlantı |
|---|---|---|---|---|
| Ambulance | `Content/Fab/Ambulance/` | RCC Design | CC BY | https://www.fab.com/listings/bb9192b4-d0de-47ba-820d-e11fdea5ba29 |
| HOSPITAL BED LOW POLY | `Content/Fab/HOSPITAL_BED_LOW_POLY/` | Oobe-Xr Srl | Fab Standard | https://www.fab.com/listings/833b6c3d-cb22-466a-9324-4ab5c36b0c9a |

112 kaplaması (`T_Ambulans_*`) proje içinde `Tools/ambulans/ambulans_kaplama.py` ile üretildi.

## İtfaiye Merkezi (2026-12-24)

| Varlık Adı | Dosya Yolu | Yazar | Lisans | Bağlantı |
|---|---|---|---|---|
| Working Fire Safety Set | `Content/SocketAndPivot/FireSafety/` | Socket and Pivot (Fab) | Fab Standard (ücretsiz) | https://www.fab.com/listings/c9ff3f3d-162b-4990-b9f7-088ec93183e0 |

Bina, dolaplar, ceketler ve garaj donanımı (`Content/FireSimulation/Istasyon/`) proje içinde Blender ile üretildi: `Tools/istasyon/istasyon_modelleri.py`.

## Karakter ve Efektler (2026-12-24)

| Varlık Adı | Dosya Yolu | Yazar | Lisans | Bağlantı |
|---|---|---|---|---|
| M5 VFX Vol2. Fire and Flames (Niagara) | `Content/M5VFXVOL2/` | M5VFX | Fab Standard | https://www.fab.com/listings/c5b0270a-a295-4644-a4be-42cb1e56a197 |
| Realistic Fire & Explosion VFX Vol.1 FREE Starter Pack | `Content/Fire_EXP_Vol01_Free/` | DeepBlues | Fab Standard | https://www.fab.com/listings/2adf4e4e-5f1d-4543-9e8c-192fe3c9a8ed |

Müdahale kıyafeti malzemesi, solunum tüpü, yüz maskesi (`Content/FireSimulation/Karakter/`) ile su ve kıvılcım efektleri (`NS_Su`, `NS_SuSicrama`, `NS_Kivilcim`) proje içinde üretildi. Karakterin gövdesi yukarıdaki Survival Character paketindendir, kaskı Firefighter Helmet paketindendir.

Gaz tüpünün boyası ve etiketi (`Content/FireSimulation/Models/GazTupu/`) proje içinde `Tools/gaz_tupu/gaz_etiketi.py` ile üretildi. Tüpün modeli Factory Pack V1 paketindendir.

## Ses Kayıtları (freesound.org, 2026-12-24)

Aşağıdaki gerçek kayıtlar kesilip karıştırılarak `Content/FireSimulation/Audio/` içindeki sesler yapıldı (`Tools/sesler/ses_hazirla.py`). Kayıtlar ESC-50 derlemesinden alındı; yalnızca CC0 ve CC BY lisanslı olanlar seçildi. CC BY olanlarda yazar adı belirtilmelidir.

| Kayıt | Yazar | Lisans | Kullanıldığı ses | Bağlantı |
|---|---|---|---|---|
| lg fire5.wav | lgarrett | CC-BY | Fire_Crackle | http://www.freesound.org/people/lgarrett/sounds/17150/ |
| fire.mp3 | markfrancombe | CC-BY | Fire_Crackle | http://www.freesound.org/people/markfrancombe/sounds/17565/ |
| MABEL 1.aif | Bobby Beck | CC0 | Animal_Deer, Animal_Panic | http://www.freesound.org/people/Bobby%20Beck/sounds/32318/ |
| fire_medium_loop.wav | PhreaKsAccount | CC-BY | Fire_Loop, Fire_Rumble | http://www.freesound.org/people/PhreaKsAccount/sounds/46272/ |
| 20080322.wind.light.wav | dobroide | CC-BY | Amb_Gece, Amb_Yol | http://www.freesound.org/people/dobroide/sounds/51035/ |
| 20080322.wind.medium.wav | dobroide | CC-BY | Amb_Orman | http://www.freesound.org/people/dobroide/sounds/51036/ |
| door hinge squeak creak o,c.aiff | kyles | CC0 | Structure_Creak | http://www.freesound.org/people/kyles/sounds/51805/ |
| rain.ogg | thammo | CC0 | Hose_Water_Spray | http://www.freesound.org/people/thammo/sounds/54958/ |
| dog barking.wav | Tomlija | CC-BY | Animal_Fox | http://www.freesound.org/people/Tomlija/sounds/97392/ |
| Vent - wind (1).wav | Glaneur de sons | CC-BY | Amb_Fabrika | http://www.freesound.org/people/Glaneur%20de%20sons/sounds/104952/ |
| Vent - wind (1).wav | Glaneur de sons | CC-BY | Amb_Yol | http://www.freesound.org/people/Glaneur%20de%20sons/sounds/104952/ |
| samurai_tailpipe.wav | Corsica_S | CC-BY | Amb_Yol | http://www.freesound.org/people/Corsica_S/sounds/106015/ |
| samurai_tailpipe.wav | Corsica_S | CC-BY | Amb_Yol | http://www.freesound.org/people/Corsica_S/sounds/106015/ |
| Tent - int - rain on canvas.wav | soundmary | CC0 | Hose_Water_Spray | http://www.freesound.org/people/soundmary/sounds/117625/ |
| FireBurning_v2.wav | pcaeldries | CC-BY | Fire_Crackle | http://www.freesound.org/people/pcaeldries/sounds/30322/ |
| Fire In Woodburning Stove.wav | Benboncan | CC-BY | Fire_Crackle | http://www.freesound.org/people/Benboncan/sounds/61311/ |
| rain_on_greenhouse.mp3 | j1987 | CC0 | Fire_Sizzle | http://www.freesound.org/people/j1987/sounds/73027/ |
| tos2(16.01.2009).ogg | aneolus | CC0 | Civilian_Cough | http://www.freesound.org/people/aneolus/sounds/87795/ |
| winter wind 01a.aiff | klangfabrik | CC0 | Amb_Orman | http://www.freesound.org/people/klangfabrik/sounds/117504/ |
| winter wind 01a.aiff | klangfabrik | CC0 | Amb_Orman | http://www.freesound.org/people/klangfabrik/sounds/117504/ |
| barrage_of_crickets_chirping.wav | ianjuby | CC0 | Amb_Gece, Amb_Orman | http://www.freesound.org/people/ianjuby/sounds/134802/ |
| Fire Burning | andydonaldson6 | CC-BY | Fire_Pop | http://www.freesound.org/people/andydonaldson6/sounds/147965/ |
| helicopter.wav | soundingoffagain | CC0 | Helikopter | http://www.freesound.org/people/soundingoffagain/sounds/150979/ |
| helicopter.wav | soundingoffagain | CC0 | Helikopter | http://www.freesound.org/people/soundingoffagain/sounds/150979/ |
| rain recording.mp3 | Keygenerator | CC0 | Fire_Extinguished, Fire_Sizzle | http://www.freesound.org/people/Keygenerator/sounds/157615/ |
| glass-explosion_01.ogg | C_Rogers | CC0 | Glass_Break | http://www.freesound.org/people/C_Rogers/sounds/203371/ |
| Sylvia communis (slavka gray). | urupin | CC-BY | Animal_Bird | http://www.freesound.org/people/urupin/sounds/159609/ |
| Crickets Orchestra.flac | Znalac | CC0 | Amb_Gece | http://www.freesound.org/people/Znalac/sounds/163697/ |
| Fire.wav | Adam_N | CC0 | Fire_Loop, Fire_Rumble, Fire_Whoosh | http://www.freesound.org/people/Adam_N/sounds/164661/ |
| Fire Crackling 01.wav | kingsrow | CC0 | Fire_Rumble | http://www.freesound.org/people/kingsrow/sounds/181563/ |
| engine2_idle_loop2.wav | ReadeOnly | CC0 | Amb_Yol | http://www.freesound.org/people/ReadeOnly/sounds/186936/ |
| 111224_04 wind.WAV | toiletrolltube | CC0 | Amb_Orman | http://www.freesound.org/people/toiletrolltube/sounds/179496/ |
| Burning Fire | Vurca | CC0 | Fire_Crackle, Fire_Loop | http://www.freesound.org/people/Vurca/sounds/189212/ |
| EXT_RainInPuddle.wav | jongrubbs | CC0 | Hose_Water_Spray | http://www.freesound.org/people/jongrubbs/sounds/202898/ |
| big crane idle  | Yuval | CC-BY | Truck_Engine | http://www.freesound.org/people/Yuval/sounds/209992/ |
| big crane idle  | Yuval | CC-BY | Truck_Engine | http://www.freesound.org/people/Yuval/sounds/209992/ |
| burning-fire-steam.wav | laribum | CC0 | Fire_Rumble | http://www.freesound.org/people/laribum/sounds/213802/ |
| Wind at door howling 4.wav | Bosk1 | CC-BY | Amb_Fabrika, Amb_Gece | http://www.freesound.org/people/Bosk1/sounds/217186/ |
| Wind at door howling 4.wav | Bosk1 | CC-BY | Amb_Gece, Amb_Yol | http://www.freesound.org/people/Bosk1/sounds/217186/ |
| Idle and Rev - Engine.wav | wikusv | CC-BY | Amb_Fabrika | http://www.freesound.org/people/wikusv/sounds/232272/ |
| voice of birds | moloch777 | CC-BY | Amb_Orman | http://www.freesound.org/people/moloch777/sounds/242490/ |
| voice of birds recorded in the forest | moloch777 | CC-BY | Amb_Orman | http://www.freesound.org/people/moloch777/sounds/242491/ |
| BIRDS | Julien Nicolas | CC-BY | Amb_Orman | http://www.freesound.org/people/Julien%20Nicolas/sounds/243459/ |
| BIRDS | Julien Nicolas | CC-BY | Amb_Orman | http://www.freesound.org/people/Julien%20Nicolas/sounds/243459/ |
| Diesel-drive2.wav | fastson | CC0 | Amb_Fabrika | http://www.freesound.org/people/fastson/sounds/243773/ |
| Cat meow | philsapphire | CC0 | Cat_Meow | http://www.freesound.org/people/philsapphire/sounds/256452/ |

## Bu proje için üretilenler (26. adım)

| Dosya | Kaynak |
|---|---|
| `Models/Merdiven/SM_Merdiven_Alt`, `SM_Merdiven_Ust` | `Tools/merdiven/merdiven_modeli.py` ile üretildi, dış lisans yok |
| `Audio/Ladder_Step` | Sentezlenmiş ses, dış lisans yok |
