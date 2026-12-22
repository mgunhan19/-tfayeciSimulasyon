# İtfaiye Simülasyonu: Oyun Tasarım Dokümanı (GDD)

Sürüm: 0.2 (2026-12-22)

Bu dosya projenin ana kaynağıdır. Her işten önce okunur ve iş buna göre yapılır. Tasarım kararı değişirse önce bu dosya güncellenir. Yapılan her değişiklik `DEGISIKLIKLER.md` dosyasına yazılır.

Senaryo, tuş ve sınıf bilgileri `SCENARIOS_GUIDE.md` dosyasından ve `Source` klasöründeki dosya adlarından alındı. Oyun içinde tek tek test edilmedi.

## 1. Özet

- Tür: Oynanabilir itfaiyeci ve kurtarma simülasyonu
- Motor: Unreal Engine 5.8, C++ ve Python
- Görsel hedef: Gerçekçi, düzenli ortam ve objeler

## 2. Oyun akışı

1. Senaryo yaklaşık 10 saniyelik sinematikle açılır. Sinematik bitince oyun otomatik başlar.
2. Merkezden ihbar gelir. İhbar biçimi her senaryoda aynıdır.
3. Oyuncu itfaiye aracını senaryoya özel güzergâhta sürerek olay yerine gider.
4. Oyuncu öncelik sırasına göre müdahale eder.
5. Yangın söndürülür, kurtarma tamamlanır, sonuç gösterilir.

## 3. Tasarım kuralları

- Yangın, itfaiye aracından çekilen hortumla söndürülür. Yangın tüpü yoktur.
- İlk yardım çantası hiçbir senaryoda bulunmaz.
- Yangın türü ihbara göre değişir. Bazı türlerde köpük kullanılır.
- `E` tuşu yakındaki en önemli işi yapar. Sıra: dolap, kapı, kaza aracı, kedi, şalter, vana, kazazede, araca binme.
- Ekrana geri bildirim yazısı konmaz (örneğin "yangın sıçradı" veya "kazazede taşındı"). Yalnızca basılacak tuş, işin neden yapılamadığı ve tehlike yazılır.
- Her ipucu ekranda görünür. Yeni ipucu `UFireHintSubsystem::Show` ile yazılır, `AddOnScreenDebugMessage` kullanılmaz.
- Yangın her zaman hortumun yetişebileceği yükseklikte çıkar. Ormanda ağaç tepesinde ve 3,5 metreden yüksek arazide yangın başlamaz.
- Orman yangını oyuncu varana kadar en fazla 4 yeni noktaya yayılır. Asıl yayılma oyuncu 30 metreye yaklaşınca başlar.
- İki yeni orman yangını arasında en az 6 saniye geçer.
- Hortum menzili pompa basıncına bağlıdır: 8 bar 14 m, 12 bar 18 m, 16 bar 23 m.
- Öncelik sırası vardır: önce doğalgaz ve elektrik kapatılır.
- Oyuncu ne yapacağını bilmiyorsa ipucu ve yönlendirme sistemi yardım eder (örneğin elektriğin nereden kapatılacağı).
- Merdiven araç üzerinde durur. Oyuncu merdiveni kendisi yerleştirir ve ona tırmanabilir.
- İtfaiyeci istasyondaki direkten yavaşça aşağı kayar.
- Zorluk seçimi yoktur. Bütün görevler Normal zorlukta açılır.
- Puanlar, süreler ve ayarlar oyun kapanınca silinmez.

## 4. Senaryolar

Haritalar: `Content/FireSimulation/Levels/`

| Senaryo | Harita | Ana mekanik |
|---|---|---|
| A: Orman yangını | `Lvl_ForestWildfire` | Rüzgârla hızlı yayılan yangın, kampçı kurtarma, hayvanlar |
| B: Kedi kurtarma | `Lvl_CatRescue` | Yangın yok. Merdiveni kur, tırman, kediyi indir |
| C: Apartman yangını | `Lvl_ApartmentFire` | Alarm, direk, sürüş, elektrik, gaz, 2 sivil |
| D: Trafik kazası | `Lvl_TrafficAccident` | Araç yangını, hidrolik kesiciyle sürücü kurtarma |
| E: Kimyasal fabrika | `Lvl_ChemicalFactory` | Solvent varilleri, gaz, elektrik, 2 işçi tahliyesi |
| Ana menü | `Lvl_MainMenu` | Senaryo seçimi ve ayarlar |

Orman senaryosunda hayvanlar yangından uzağa yönlendirilir. Yanan hayvan yangının yayılmasını etkiler.

## 5. Ana menü

Ana menü bir itfaiye garajıdır. Ortada kırmızı itfaiye aracı durur, arkada yangın görünür.

- Düğmeler: İhbarlar, Sicil, Ayarlar, Çıkış, Göreve Başla.
- Her panel açılınca kamera aracın başka bir açısına kayar. Aynı düğme paneli kapatır.
- Kamera fareyi hafifçe izler.
- Göreve Başla: siren çalar, tepe lambaları yanar, kamera aracın önüne gelir, ekran kararır ve görev açılır.
- Tuşlar: ok tuşları senaryo değiştirir, Enter görevi başlatır, ESC paneli kapatır.
- Renkler: koyu lacivert panel, turuncu çizgi, kırmızı vurgu, sarı başlat düğmesi.

### Oyun içi ekran

Ana menüyle aynı renkler kullanılır. Kutular üst üste binmez.

| Yer | İçerik |
|---|---|
| Sol üst | Süre, yangın ve sivil sayısı, sıradaki iki görev (`TAB`: hepsi) |
| Üst orta | İhbar, yapılacak iş, tehlike, telsiz |
| Sağ üst | Rüzgâr (orman görevi) |
| Sol alt | Sağlık, oksijen, enerji, ısı, hortumdaki madde |
| Alt orta | Yakındaki işin tuşu, araçta sürüş göstergesi |

## 6. Kontroller

| Tuş | İşlev |
|---|---|
| W A S D | Hareket, araç sürüşü, merdivende tırmanma |
| E | Araca bin/in, şalter, vana, kazazede, kedi, hidrolik kesici |
| R | Araç yanında hortum çek, araçtan uzakta su vanasını aç/kapa |
| Sol fare | Su püskürt |
| Q veya B | Su, köpük, kuru toz değiştir |
| K | Merdiveni araçtan indir, sabitle |
| F | Merdivene tırman/in, fener, direkten kayma |
| 3 veya N | Termal kamera |
| Ctrl | Eğil |
| C / H | Araç kamerası / siren |
| Space veya Enter | Sinematiği atla |
| TAB | Görev paneli |
| - / + veya PageDown / PageUp | Ses kıs / aç |
| M | Sesi kapat |
| Enter / ESC (görev sonu) | Ana menüye dön |

## 7. Ana sınıflar

| Sistem | Sınıf |
|---|---|
| Oyuncu | `FirefighterCharacter` |
| Araç | `FireTruckVehicle` |
| Yangın ve yayılma | `FireActor`, `FlammableComponent`, `WildfireWindController` |
| Görev ve öncelik | `FireMissionManager`, `MissionPriorityDataAsset`, `PriorityGuidanceBeacon` |
| Kayıt | `FireSimGameInstance`, `FireSimSaveGame` |
| Senaryo | `FireScenarioManager`, `ScenarioDataAsset`, `ScenarioIntroDirector` |
| Kurtarma | `CivilianVictim`, `RescueCatActor`, `TelescopicLadderActor`, `TrappedVehicleActor` |
| Hayvanlar | `ForestAnimalActor` |
| Tesisat | `ElectricPanelActor`, `GasValveActor` |
| Arayüz | `FireSimulationHUD`, ana menüde `WBP_AnaMenu` ve `BP_MenuYonetmen` |

## 8. Kontrol edilecekler

- [ ] Orman senaryosunda itfaiye aracı görünüyor mu?
- [ ] Kedi senaryosunda kedi görünüyor mu, merdivene çıkılabiliyor mu?
- [ ] Apartmanda bütün karakterler görünüyor mu?
- [x] İlk yardım çantası oyundan kaldırılmış: `FireMissionManager` görev başlarken sahnedeki çantaları siliyor. Ölü kod ve `SCENARIOS_GUIDE.md` içindeki eski ifade duruyor.
- [x] Yangın tüpü görünümü tamamen kaldırılacak. `FireExtinguisher` sınıfı silinmez, çünkü hortumun su ve köpük mantığını taşır. Tüpü görünür yapan satır 2026-12-22 tarihinde düzeltildi. Kullanıcı onayladı.
- [x] Ana menü: tam ekranda görünüm, müzik ve ses düzeyi, ses ve grafik düğmeleri kullanıcı onayladı.
- [ ] Kalıcı kayıt (puan, süre, ses, grafik) yazıldı. Tam derlemeden sonra denenecek.
- [ ] İpuçları, tuşlar ve görev sonu dönüşü yazıldı. Tam derlemeden sonra denenecek.
- [ ] Orman yangınının yere inmesi ve yeni su menzili ve varış öncesi yayılma sınırı yazıldı. Derleme ve oyun içi test bekliyor.
- [x] Termal kamera (`3` veya `N`) düzeltildi. Editörde çalıştı.
- [ ] Hayvanlar yerde kalıyor ve hayvan görevi doğru sayılıyor mu? Derlendi, oyun içi test bekliyor.
- [ ] Yeni oyun içi ekran ve kaldırılan yazılar. Derlendi, oyun içi test bekliyor.
- [ ] Görev sonu ekranları (zafer ve başarısızlık) yeni görünüme geçecek.
