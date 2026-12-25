# İtfaiye Simülasyonu: Oyun Tasarım Dokümanı (GDD)

Sürüm: 0.2 (2026-12-22)

Bu dosya projenin ana kaynağıdır. Her işten önce okunur ve iş buna göre yapılır. Tasarım kararı değişirse önce bu dosya güncellenir. Yapılan her değişiklik `DEGISIKLIKLER.md` dosyasına yazılır.

Senaryo, tuş ve sınıf bilgileri `SCENARIOS_GUIDE.md` dosyasından ve `Source` klasöründeki dosya adlarından alındı. Oyun içinde tek tek test edilmedi.

## 1. Özet

- Tür: Oynanabilir itfaiyeci ve kurtarma simülasyonu
- Motor: Unreal Engine 5.8, C++ ve Python
- Görsel hedef: Gerçekçi, düzenli ortam ve objeler

## 2. Oyun akışı

0. Yeni oyuncu önce eğitimi oynar. Eğitim bitmeden senaryolar açılmaz.
1. Senaryo yaklaşık 10 saniyelik sinematikle açılır. Sinematik bitince oyun otomatik başlar.
2. Merkezden ihbar gelir. İhbar biçimi her senaryoda aynıdır.
3. Oyuncu itfaiye aracını senaryoya özel güzergâhta sürerek olay yerine gider.
4. Oyuncu öncelik sırasına göre müdahale eder.
5. Yangın söndürülür, kurtarma tamamlanır, sonuç gösterilir.

## 3. Tasarım kuralları

- Yangın, itfaiye aracından çekilen hortumla söndürülür. Yangın tüpü yoktur.
- İlk yardım çantası hiçbir senaryoda bulunmaz.
- Yangın türü ihbara göre değişir. Bazı türlerde köpük kullanılır.
- `E` tuşu yakındaki en önemli işi yapar. Sıra: dolap, kapı, kaza aracı, kedi, şalter, vana, kazazede. İtfaiye aracına yalnızca `V` ile binilir ve inilir.
- Yön okları yalnızca istasyonda görünür. Oyuncu araçla yola çıkınca kapanır.
- İstasyon olay yerinden uzaktadır, arada virajlı yol vardır. Görev süresi yolda da işler.
- Hortum ve taşınan kazazede duvardan geçmez, kapıdan dolanır.
- Ekrana geri bildirim yazısı konmaz (örneğin "yangın sıçradı" veya "kazazede taşındı"). Yalnızca basılacak tuş, işin neden yapılamadığı ve tehlike yazılır.
- Her ipucu ekranda görünür. Yeni ipucu `UFireHintSubsystem::Show` ile yazılır, `AddOnScreenDebugMessage` kullanılmaz.
- Yangın her zaman hortumun yetişebileceği yükseklikte çıkar. Ormanda ağaç tepesinde ve 3,5 metreden yüksek arazide yangın başlamaz.
- Oyuncu olay yerine varana kadar kazazedenin sağlığı, bina sağlamlığı ve varil basıncı değişmez, yangın yeni eşyalara sıçramaz.
- Orman yangını oyuncu varana kadar en fazla 4 yeni noktaya yayılır. Asıl yayılma oyuncu 30 metreye yaklaşınca başlar.
- İki yeni orman yangını arasında en az 6 saniye geçer.
- Hortum menzili pompa basıncına bağlıdır: 8 bar 14 m, 12 bar 18 m, 16 bar 23 m.
- Duman yangının büyüklüğüne ve yanan maddeye göre değişir, ormanda rüzgârla eğilir. Odada görüşü tamamen kapatmaz. Termal kamera dumanın arkasını gösterir.
- Yanık izi yangınla büyür ve yangın sönünce kalır.
- Öncelik sırası vardır: önce doğalgaz ve elektrik kapatılır.
- Oyuncu ne yapacağını bilmiyorsa ipucu ve yönlendirme sistemi yardım eder (örneğin elektriğin nereden kapatılacağı).
- Merdiven araç üzerinde durur. Oyuncu onu omzunda taşır, önizlemenin gösterdiği yere kurar ve tırmanır. Merdiven hep 70 derece açıyla yaslanır.
- Merdivende eller ve ayaklar 30 cm aralıklı basamaklara basar. Kedi taşınırken bir el merdivende kalır.
- Kedi yalnızca merdivenin tepesinden alınır.
- İtfaiyeci istasyondaki direğe iki eliyle tutunur ve dönerek iner. `S` hızlandırır, `W` yavaşlatır.
- Zorluk seçimi yoktur. Bütün görevler Normal zorlukta açılır.
- Puanlar, süreler ve ayarlar oyun kapanınca silinmez.

### Ses kuralı

- Siren ihbar gelince veya araca binince çalmaz. Araç yola çıkınca açılır, olay yerine yaklaşınca susar. Oyuncu `H` ile değiştirir.
- Park halindeki ambulans siren çalmaz.
- Hiçbir ses diğerlerini bastırmaz.
- Yangın sesi yalnızca olay yerinde, ateşe 20 metreden yakınken duyulur.
- Her senaryonun kısık bir ortam sesi vardır: ormanda kuş ve rüzgâr, kedi ve apartmanda gece, kazada otoyol, fabrikada makine uğultusu.
- Her hayvan kendi sesini çıkarır. Sesler gerçek kayıttır.

### Hareket kuralı

- Her önemli iş görünen bir hareketle yapılır: giyinme, kapı kırma, balta, kaldırma, yere bırakma, hidrolik kesici.
- Hareket bitene kadar oyuncu yürüyemez.
- Yaralı kazazede sendeleyerek yürür. Bırakılınca önce diz çöker, sonra yere uzanır.
- Oyuncu göreve yatakta uyuyarak başlar. `T` ile doğrulur, yatağın kenarına oturur ve ayağa kalkar.
- Olay yerinde 112 ambulansı ve tekerlekli sedye bekler. Kazazede sedyeye uzanınca kurtarılmış sayılır. Boş sedye yoksa yere yatar.
- Kaza senaryosunda kazazede kapı kesilene kadar aracın içindedir.

### Model kuralı

- Görünen nesneler gerçekçi modellerden yapılır. Küp, koni ve küre yalnızca görünmez çarpışma veya yedek olarak kalır.
- Yeni modelin lisansı `ASSET_CREDITS.md` dosyasına yazılır, Fab paketi `.gitignore` dosyasına eklenir.
- Orman hayvanları: geyik, yavru geyik, tilki, karga.
- Oyuncu gerçek bir insandır. İstasyonda lacivert kıyafetle uyanır. Dolaptan reflektörlü müdahale kıyafetini, solunum tüpünü, maskeyi ve kaskı sırayla giyer.
- Hortum en çok 80 metre uzar. Sınırda oyuncu yalnızca daha uzağa gidemez; dönebilir ve su sıkabilir.

### Paket kuralı

- Kodun yolundan yüklediği her içerik `DA_PaketIcerigi` listesinde bulunur.
- Kodun ismiyle aradığı her sahne nesnesi `Ad:<isim>` etiketi taşır.
- Harita ya da kod değişince başlangıç `itf.PaketGibi 1` ile de denenir.

### Eğitim kuralı

- Eğitim 19 adımdır. Her adımda tek iş ve tek tuş anlatılır.
- Eğitmen karakteri sıradaki yere yürür ve hedefi gösterir. Oklar ve ışık sütunu aynı hedefe bakar.
- Eğitimde oyuncu ölmez, süre dolmaz, alarm çalmaz.
- Eğitim bitince beş senaryo açılır. Eğitim menüden yeniden oynanabilir.

## 4. Senaryolar

Haritalar: `Content/FireSimulation/Levels/`

| Senaryo | Harita | Ana mekanik |
|---|---|---|
| Eğitim | `Lvl_Egitim` | Giyinme, direk, sürüş, su ve köpük, elektrik, termal kamera, kapı, kazazede, merdiven |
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
- Menü, eğitim bitene kadar "Eğitim" seçili açılır. Senaryolar listede soluk görünür.
- Her panel açılınca kamera aracın başka bir açısına kayar. Aynı düğme paneli kapatır.
- Kamera fareyi hafifçe izler.
- Göreve Başla: siren çalar, tepe lambaları yanar, kamera aracın önüne gelir, ekran kararır ve görev açılır.
- Tuşlar: ok tuşları senaryo değiştirir, Enter görevi başlatır, ESC paneli kapatır.
- Renkler: koyu lacivert panel, turuncu çizgi, kırmızı vurgu, sarı başlat düğmesi.

### Yıldız ve rütbe

- Her görevde 3 yıldız vardır: görevi tamamla, hata yapma, en az 45 saniye kala bitir.
- Kazanılan görevlerin puanı birikir. Rütbeler: İtfaiye Eri (0), İtfaiye Onbaşısı (2500), İtfaiye Çavuşu (7000), İtfaiye Amiri (15000), Grup Amiri (30000), İtfaiye Müdürü (60000).
- Yıldızlar ihbar listesinde, rütbe Sicil panelinde ve görev sonunda görünür.
- Yıldız ve rütbe hiçbir senaryoyu kilitlemez.
- Oyun sırasında yalnızca puan değişimi sayı olarak görünür. Başka geri bildirim yazısı eklenmez.

### Yükleme ekranı

- Her harita geçişinde görünür. Siyah ekran kullanılmaz.
- İçerik: senaryonun kendi görseli, adı, yeri, bir ipucu ve ilerleme çubuğu.
- Yeni harita akıcı çalışınca kapanır. Açıkken görev süresi işlemez.
- Kodda harita `OpenLevel` ile doğrudan açılmaz, `TravelWithLoadingScreen` kullanılır.

### Oyun içi ekran

Ana menüyle aynı renkler kullanılır. Kutular üst üste binmez.

| Yer | İçerik |
|---|---|
| Sol üst | Süre, yangın ve sivil sayısı, sıradaki iki görev (`TAB`: hepsi) |
| Üst orta | İhbar, yapılacak iş, tehlike, telsiz |
| Sağ üst | Rüzgâr (orman görevi) |
| Sol alt | Sağlık, oksijen, enerji, ısı, hortumdaki madde |
| Alt orta | Yakındaki işin tuşu, araçta sürüş göstergesi |

### Görev sonu ekranı

Başarı ve başarısızlık aynı düzeni kullanır. Solda sonuçlar, sağda puan, derece, en iyi puan ve hatalar bulunur. Yalnızca o görevde anlamı olan satırlar görünür.

## 6. Kontroller

| Tuş | İşlev |
|---|---|
| W A S D | Hareket, araç sürüşü, merdivende tırmanma |
| V | İtfaiye aracına bin / in |
| E | Şalter, vana, kazazede, kedi, hidrolik kesici |
| R | Araç yanında hortum çek, araçtan uzakta su vanasını aç/kapa |
| Sol fare | Su püskürt, balta seçiliyse savur |
| E (kapıda basılı) | Kapıyı tekmele |
| 1 / 2 | Hortum / balta |
| Q veya B | Su, köpük, kuru toz değiştir |
| K | Merdiveni araçtan indir, kur, geri al |
| F | Merdivene çık, yere kadar in, fener, direkten kayma |
| 3 veya N | Termal kamera |
| Ctrl | Eğil |
| C / H | Araç kamerası / siren |
| Space veya Enter | Sinematiği atla |
| TAB | Görev paneli |
| - / + veya PageDown / PageUp | Ses kıs / aç |
| M | Sesi kapat |
| R (görev sonu) | Görevi tekrar oyna |
| ESC (görev sonu) | Ana menüye dön |
| Enter (görev sonu) | Başarıda ana menü, başarısızlıkta tekrar |

## 7. Ana sınıflar

| Sistem | Sınıf |
|---|---|
| Oyuncu | `FirefighterCharacter` |
| Araç | `FireTruckVehicle` |
| Yangın ve yayılma | `FireActor`, `FlammableComponent`, `WildfireWindController` |
| Görev ve öncelik | `FireMissionManager`, `MissionPriorityDataAsset`, `PriorityGuidanceBeacon` |
| Eğitim | `TrainingDirector` |
| Kayıt | `FireSimGameInstance`, `FireSimSaveGame` |
| Senaryo | `FireScenarioManager`, `ScenarioDataAsset`, `ScenarioIntroDirector` |
| Kurtarma | `CivilianVictim`, `VictimAnimInstance`, `RescueCatActor`, `TelescopicLadderActor`, `TrappedVehicleActor`, `AmbulanceActor` |
| Hayvanlar | `ForestAnimalActor` |
| Tesisat | `ElectricPanelActor`, `GasValveActor` |
| Arayüz | `FireSimulationHUD`, ana menüde `WBP_AnaMenu` ve `BP_MenuYonetmen` |

## 8. Kontrol edilecekler

- [ ] Orman senaryosunda itfaiye aracı görünüyor mu?
- [x] Kedi senaryosu: merdiven kuruldu, kedi alındı ve sahibine bırakıldı (2026-12-25).
- [ ] Apartmanda bütün karakterler görünüyor mu?
- [x] İlk yardım çantası oyundan kaldırılmış: `FireMissionManager` görev başlarken sahnedeki çantaları siliyor. Ölü kod ve `SCENARIOS_GUIDE.md` içindeki eski ifade duruyor.
- [x] Yangın tüpü görünümü tamamen kaldırılacak. `FireExtinguisher` sınıfı silinmez, çünkü hortumun su ve köpük mantığını taşır. Tüpü görünür yapan satır 2026-12-22 tarihinde düzeltildi. Kullanıcı onayladı.
- [x] Ana menü: tam ekranda görünüm, müzik ve ses düzeyi, ses ve grafik düğmeleri kullanıcı onayladı.
- [ ] Kalıcı kayıt (puan, süre, ses, grafik) yazıldı. Tam derlemeden sonra denenecek.
- [ ] İpuçları, tuşlar ve görev sonu dönüşü yazıldı. Tam derlemeden sonra denenecek.
- [ ] Orman yangınının yere inmesi ve yeni su menzili ve varış öncesi yayılma sınırı yazıldı. Derleme ve oyun içi test bekliyor.
- [x] Termal kamera (`3` veya `N`) düzeltildi. Editörde çalıştı.
- [ ] Hayvanlar yerde kalıyor ve hayvan görevi doğru sayılıyor mu? Derlendi, oyun içi test bekliyor.
- [x] Yeni oyun içi ekran: orman görevinde editörde çalıştı, kullanıcı sorun bildirmedi.
- [ ] Görev sonu ekranları yeni görünümde yazıldı. Derleme ve oyun içi test bekliyor.
- [ ] Duman ve yanık izi koda bağlandı. Derleme, oyun içi test ve hız kontrolü bekliyor.
- [ ] Gerçekçi modeller (hayvan, kedi, sivil, otomobil, helikopter, kask) koda bağlandı. Derleme ve oyun içi test bekliyor.
- [ ] Beş haritanın yeni çevresi yerleştirildi. Oyun içi hız ve çarpışma kontrolü bekliyor.
- [x] İtfaiye merkezi beş haritada aynı gerçekçi binadır. Modeller `Tools/istasyon/istasyon_modelleri.py` ile üretilir, haritadaki parçaların adı `Station_` ile başlar.
- [x] İtfaiyecinin gövdesi gerçek insan modeli, kıyafeti ve solunum cihazı gerçekçi. Beş senaryoda denendi.
- [ ] Yeni sesler ve siren zamanı yazıldı. Derleme ve oyun içi test bekliyor.
- [ ] Araç içindeki kazazede ve yeni hareketler yazıldı. Derleme ve oyun içi test bekliyor.
