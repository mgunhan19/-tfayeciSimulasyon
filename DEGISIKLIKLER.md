# Değişiklik Günlüğü

En yeni kayıt en üstte durur. Her kayıt neyin, nerede ve neden değiştiğini yazar.

## 2026-12-25 (28): Yavaş yayılan yangın, yıldızlar ve rütbe

**Durum:** Yangın yayılması ölçüldü. Apartmanda varışta 4, 38 saniye sonra 5, 100 saniye sonra 11 yangın (eskiden 10 saniyede 12). Ormanda varışta 7, 46 saniye sonra 10, 109 saniye sonra 14. Derlendi. Hayvanlar sırayla tutuşuyor: müdahalesiz 46 saniyede ölen yok, 106 saniyede 8 hayvanın 5'i ölüyor (sıra eklenmeden önce 7). Menüdeki yıldızlar ve rütbe, puan bildirimi (+150) ve görev sonu ekranı apartmanda görüldü. Görev sonu ekranını görmek için yangınlar elle söndürüldü ve karakter taşındı; görev baştan sona oynanmadı.

**Yangın:** Eşyalar aynı anda tutuşmaz. İlk eşya varıştan yaklaşık 18 saniye sonra, sonrakiler en az 18 saniye arayla tutuşur; bir görevde en fazla 6 eşya. Ormanda iki yeni yangın arası 6 saniyeden 15 saniyeye çıktı, ek yangın sınırı 24'ten 12'ye indi.

**Hayvanlar:** Varıştan 46 saniye sonra 8 hayvanın hepsi ölüyordu, çünkü her yakın yangının dumanı ayrı zarar veriyordu. Artık yalnızca en yakın yangın zarar verir, yanan hayvan daha geç ölür ve hayvan ateşe daha yakınken tutuşur. İki hayvanın tutuşması arasında en az 12 saniye vardır. Kaybedilen hayvan "hata" sayılmaz; sonuç listesinde görünür.

**Oyunlaştırma:** Görev başına 3 yıldız (tamamla, hata yapma, en az 45 saniye kala bitir). Kazanılan puanlar birikir ve rütbe yükselir. Puan değişince görev kutusunun altında kısa süre "+200" gibi bir sayı görünür. Yıldızlar hiçbir senaryoyu kilitlemez.

| Nerede | Ne değişti |
|---|---|
| `FlammableComponent.cpp`, `FireMissionManager.*` | Eşyaların sırayla tutuşması (`ReserveFurnitureFire`). Yıldız koşulları |
| `Scenarios/WildfireWindController.h` | Orman yayılma değerleri |
| `Scenarios/ForestAnimalActor.*` | Hayvanların tutuşma mesafesi ve zarar değerleri |
| `FireSimSaveGame.h`, `FireSimGameInstance.*` | Yıldız ve hizmet puanı kaydı, rütbeler, menüye yerleştirme (`DecorateMainMenu`) |
| `FireSimulationHUD.h`, `FireSimulationHUD_InGame.cpp` | Puan bildirimi. Görev sonunda yıldızlar ve rütbe çubuğu |
| `UI/T_Yildiz`, `Tools/yildiz/` | Yeni: yıldız simgesi (bu proje için çizildi) |
| `DA_PaketIcerigi`, `Tools/paket/paket_listesi.json` | Yıldız simgesi eklendi (`DA_PaketIcerigi`: 219) |

## 2026-12-25 (27): Yükleme ekranı ve küçük düzeltmeler

**Yükleme ekranı:** Haritaya geçerken siyah ekran yerine senaryonun görseli, adı, yeri, bir ipucu ve ilerleme çubuğu görünür. Ekran, yeni harita akıcı çalışınca kapanır (en geç 7 saniye). Ana menüye dönüşte ve yeniden başlatmada da çıkar. Yükleme ekranı açıkken görev süresi işlemez.

**Düzeltilen hatalar:**

- Araç tavanındaki yeni merdiven havada duruyordu. Tavana oturdu.
- Fabrikada araç kapının önüne park edince olay yerine varış algılanmıyordu. Artık bekleyen ambulansa 9 metre yaklaşmak da varış sayılır.
- Apartmanın kilitli kapısı camlı bir modeldi ve içerisi görünüyordu. Cam panel eski ahşapla değişti.
- Ana menü müziği iki dakika sonra susuyordu ve günlüğe sürekli hata yazılıyordu. Müzik bitince yeniden başlar.
- Uzun görev adları sol üstteki kutudan taşıyordu. Kutu en uzun ada göre genişler.
- Kaza yolundaki "YOUR STREET NAME" yazılı tabela yazısız trafik levhasıyla değişti.

| Nerede | Ne değişti |
|---|---|
| `LoadingScreenSubsystem.*` | Yeni: yükleme ekranı ve geçiş sırası |
| `FireSimGameInstance.*` | Harita geçişleri `TravelWithLoadingScreen` ile yapılır |
| `FireMissionManager.cpp` | Yükleme ekranı açıkken süre ve ihbar bekler. Ambulansa yaklaşınca varış |
| `BreachDoorActor.cpp` | Kilitli kapının cam paneli ahşap olur |
| `FireSimulationHUD_InGame.cpp` | Görev kutusunun genişliği |
| `Scenarios/TelescopicLadderActor.cpp` | Tavandaki merdivenin yeri |
| `UI/Menu/WBP_AnaMenu` | Müziğin yeniden başlaması. Düğme yazıları tıklamayı tutmaz |
| `Levels/Lvl_TrafficAccident` | `Fab_HwySign_Warn1` tabelasının modeli |
| `UI/Yukleme/`, `Tools/yukleme/` | Yeni: 7 görsel (`T_Yukleme_*`). Oyunun kendi sahnelerinden alındı |
| `DA_PaketIcerigi`, `Tools/paket/paket_listesi.json` | 7 görsel ve ahşap kapı malzemesi eklendi (`DA_PaketIcerigi`: 218) |

**Oyunda görülenler:**

- Yükleme ekranı beş senaryoda, yeniden başlatmada ve menüye dönüşte.
- Merdivenin aracın önünden alınması, kedi alınırken yana dönen kamera, tırmanırken gizlenen ok.
- Apartman, kaza ve fabrika: başlangıç, giyinme, direk ve olay yerine varış.
- Kazada kapının kesilmesi ve sürücünün ambulansa teslimi.

**Denenmeyenler:** Eğitimin yükleme ekranı, müziğin iki dakika sonra yeniden başlaması, bu üç senaryoda yangınları söndürüp görevi kazanma.

## 2026-12-25 (26): Direk, eğitim modu, ana menü, merdiven ve kedi

**Direk:** Karakter direğe uzanır, iki eliyle tutunur, bacaklarını dolar ve en az üçte iki tur dönerek iner. Kamera karakterle dönmez.

**Eski ana menü:** Yeni menü yüklenene kadar kodun çizdiği eski menü ekranda kalıyordu. Eski çizim silindi; yükleme sırasında siyah perde görünür.

**Eğitim:** Yeni oyuncu önce eğitimi oynar. Beş senaryo eğitim bitince açılır ve açık kalır. Eğitmen karakteri yürür, gösterir ve yanında bekler; yerdeki oklar ve ışık sütunu hedefi gösterir. 19 adım: uyanma, yürüme, giyinme, direk, araç, sürüş, inme, hortum, su, köpük, hortumu bırakma, elektrik, termal kamera, kapı, kazazede, ambulans, merdiveni alma, kurma, tırmanma.

**Merdiven ve kedi:** Küplerden yapılmış merdivenin yerine iki kademeli gerçekçi itfaiye merdiveni geldi. El ve ayaklar basamaklara tek tek basar. Kedi sağ kolla uzanıp alınır, göğüste taşınır, çömelerek yere bırakılır.

| Nerede | Ne değişti |
|---|---|
| `FireStationPole.*`, `VictimAnimInstance.*` | Direğe tutunma, dönme ve inme duruşu |
| `FireSimulationHUD*.cpp` | Eski menü çizimi silindi. Eğitim kartı ve eğitim sonu ekranı eklendi |
| `TrainingDirector.*` | Yeni: eğitim adımları ve eğitmen karakteri |
| `FireMissionManager.*` | Eğitim senaryosu. Eğitimde alarm, süre sonu ve başarısızlık yoktur |
| `FireSimGameInstance.*`, `FireSimSaveGame.h` | Eğitimin bittiği kaydedilir (`bTrainingCompleted`) |
| `Levels/Lvl_Egitim` | Yeni harita: istasyon, kısa yol, gündüz ışıklı beton saha, eğitim binası |
| `WBP_AnaMenu` | İhbarlar listesinin başına "Eğitim" düğmesi eklendi |
| `Tools/merdiven/`, `Models/Merdiven/` | Yeni: `SM_Merdiven_Alt`, `SM_Merdiven_Ust`, `M_MerdivenOnizleme`. Model bu proje için yapıldı |
| `Scenarios/TelescopicLadderActor.*` | Yeniden yazıldı: omuzda taşıma, yarı saydam önizleme, dikilme ve uzama, basamak basamak çıkış |
| `Scenarios/RescueCatActor.*` | Kedi yalnızca merdivenin tepesinden alınır. Uzanma, göğse çekme ve bırakma hareketleri |
| `FirefighterCharacter.*` | Merdiven ve kedi taşırken yürüyüş duruşu. Bu sırada araca binilmez, hortum alınmaz |
| `Lvl_CatRescue` | Ağacı aydınlatan `Olay_Projektor`. Merdiven ağacın dalsız tarafına kurulur |
| `Content/FireSimulation/Audio/Ladder_Step` | Yeni: basamak sesi (bu proje için üretildi) |

Durum: Derlendi. Eğitimin 19 adımı ve bitiş ekranı oyunda denendi, bitince senaryolar açıldı ve kayıt tuttu. Adımlar arasındaki uzun yollar yürünerek değil, karakter taşınarak geçildi. Kedi görevi baştan sona denendi: merdiven, tırmanma, kediyi alma, inme, teslim, görev sonu. Orman senaryosu menüden normal açılıyor.

Son derlemede eklenen üç küçük düzeltme oyunda görülmedi: kediyi alırken yana dönen kamera, merdiveni aracın önünden de alabilme, tırmanırken işaret okunun gizlenmesi.

Paket listesine 7 içerik eklendi (`DA_PaketIcerigi`: 210). `WBP_AnaMenu` listede değildir; ana menü haritası onu kendisi kullanır. `PAKET_KOD_KONTROL.bat` yeni kodla henüz çalıştırılmadı.

## 2026-12-25 (25): Paketleme öncesi hazırlık

`.exe` henüz üretilmedi. Bu adım, paketlenen oyunun editördekiyle aynı çalışması için gereken düzenlemedir.

**Neden gerekti:** Kod yatağı, kapıyı, aracı ve yanıcı eşyaları editördeki isimlerinden buluyordu; bu isimler `.exe` içinde yoktur. Kodun yol yazarak yüklediği içerikler ve PNG resimler de pakete kendiliğinden girmez.

| Nerede | Ne değişti |
|---|---|
| `SceneNames.*` | Yeni: nesnenin adını tek yerden verir. Pakette `Ad:<isim>` etiketini, etiket yoksa nesnenin kendi adını okur |
| Sekiz `.cpp` dosyası | 19 yerdeki `GetActorLabel` çağrısı `SceneNames::Get` oldu |
| Beş senaryo haritası | Kodun aradığı nesnelere `Ad:` etiketi yazıldı: apartman 160, trafik 20, kedi 8, orman 7, fabrika 7 |
| `PackageContentList.h`, `Data/DA_PaketIcerigi` | Yeni: kodun yolundan yüklediği 203 içeriğin listesi. Pakete girmelerini sağlar |
| `Content/FireSimulation/UI/`, `FireSimulationHUD.cpp` | Sekiz arayüz resmi içerik olarak alındı; kod önce bunları yükler |
| `M_FireHose_Canvas` | Nanite kullanımı açıldı; kapalıyken hortum pakette gri görünürdü |
| `Config/DefaultGame.ini` | Oyun adı, altı harita ve paket ayarları. `Levels/Yedek` pakete girmez |
| `Simulasyon_game.uproject` | Python ve MCP eklentileri yalnızca editörde yüklenir |
| `PAKET_KOD_KONTROL.bat` | Yeni: oyunun `.exe` kodunu paketlemeden derleyip hataları gösterir |
| `Tools/paket/paket_listesi.json` | İçerik listesinin kaynağı |

**Uyulacak kurallar:**

- Koda yeni bir `/Game/...` yolu yazılırsa o içerik `DA_PaketIcerigi` listesine eklenir.
- Kodun ismiyle aradığı yeni bir nesneye `Ad:<isim>` etiketi yazılır.
- Konsola `itf.PaketGibi 1` yazılınca editör isimleri paketteki gibi okur. Değer harita açılmadan önce verilir, `0` normale döndürür.

Durum: Editör ve oyun kodu hatasız derlendi. Beş harita `itf.PaketGibi 1` ile açıldı ve normal modla karşılaştırıldı: karakterin ve aracın yeri aynı. Apartmanda kamyon bağlandı, kilitli kapı kuruldu, 70 yanıcı eşya bulundu; iki modda da sonuç aynı. Etiket taramasında eksik çıkmadı.

Denenmedi: `.exe` üretilmediği için gerçek pakette görüntü, ses ve performans bilinmiyor. Paket modunda görevler baştan sona oynanmadı, yalnızca başlangıçları kontrol edildi.

## 2026-12-25 (24): Apartman başlangıcı ve ormanda ulaşılamayan ateşler

**Apartman:** Menüden açılınca görev istasyonda değil, evin içinde ve karaktersiz başlıyordu. Bu haritada oyuncu başlangıç noktası yoktu; oyun karakteri haritanın ortasında, evin dolu olduğu yerde oluşturamıyordu.

**Orman:** Kıvılcımlar yangını kayalığın arkasına ve içine sıçratıyordu (x = 2113, 2429, 3197). Oyuncu oraya ulaşamıyordu. 22. adımda arkaya taşınan bir çadır da kayalıktaki aralığın önündeydi.

| Nerede | Ne değişti |
|---|---|
| `Lvl_ApartmentFire` | `PlayerStart_Istasyon` eklendi (-26600, -6260, 490) |
| `FirefighterCharacter.*` | Doğum noktası dolu olsa da karakter oluşur. Yatakta ilk iki saniye kamera sabit; menüden gelen fare hareketi kamerayı çevirmez |
| `FirefighterCharacter.cpp` | Hortumun gereksiz köşe noktaları çözülüyor. Önceden hortum boyu gerçekte olduğundan yaklaşık %20 uzun sayılıyordu |
| `Scenarios/WildfireWindController.*` | Yangın, ilk ateşlerin çevresinden en fazla 5,2 metre uzağa yayılır (`FireAreaMarginCm`). Kaya, çadır ve bina içinde ateş başlamaz |
| `Lvl_ForestWildfire` | İki çadır yangın alanının yanına taşındı: (760, 1310) ve (1180, 1290) |
| `Config/DefaultEngine.ini` | Doku belleği 3000 MB yerine 2000 MB; 6 GB ekran kartında "Video memory exhausted" uyarısı çıkıyordu |

Durum: Derlendi. Apartman ana menüden başlatıldı: yatak, kamera ve uyanma doğru. Ormanda 2,5 dakika sonra 18 ateşin hepsi kayalığın önündeydi (en uzağı x = 1368); hortumla bu ateşin ötesine kadar yüründü.

Paketleme öncesi yapılacak iş (isimlerin etikete geçmesi) 25. adımda tamamlandı.

## 2026-12-24 (23): Gaz tüpü dokusu ve kapalı eldiven

| Nerede | Ne değişti |
|---|---|
| `Content/FireSimulation/Models/GazTupu/` | Yeni: `T_GazTupu` ve `M_GazTupu`. Sarı omuz, kırmızı gövde, "YANICI GAZ" etiketi, dipte kir ve boya çizikleri |
| `SM_gas_bottle`, `SM_gas_bottle_packfbx` (Factory Pack V1) | Eksik `T_G_a_s` dokusunu isteyen malzeme yerine `M_GazTupu` bağlandı. Fabrikadaki dört palet ve ana menüdeki üç tüp birlikte değişti |
| `Content/FireSimulation/Karakter/M_Itfaiyeci_Ten` | Yeni: parmaklar siyah deri görünüyor ve biraz kalın; yüz aynı kaldı |
| `Content/FireSimulation/Karakter/M_Itfaiyeci_Eldiven` | Yeni: eldivenin ten gibi duran kahverengi şeridi koyulaştı |
| `Tools/gaz_tupu/` | Dokuyu üreten betik ve resim |
| `.gitignore` | Fab malzemesinden türeyen iki karakter malzemesi depoya gitmez |

Durum: Tüpler fabrikada ve ana menüde, eldiven editörde yakından ve oyunda yatak sahnesinde kontrol edildi. Eksik dokuyu isteyen eski malzemeyi artık hiçbir model kullanmıyor. C++ değişmedi, derleme gerekmez.

Bilinen: İtfaiyeci yatakta da eldivenle yatıyor.

## 2026-12-24 (22): Gerçek itfaiyeci karakteri, gerçek alev ve su, yeni sesler, hortum sınırı

**Hortum hatası:** Hortum 50 metreye ulaşınca kod karakteri her karede geri ışınlıyordu. Ormanda arkadaki ateşlerde dönememe ve kamera sallanması bundandı. Sınır 80 metreye çıktı. Sınıra gelince yalnızca daha uzağa gitmek engellenir; dönmek, yana ve geri yürümek serbesttir.

**Ses hatası:** Kısa sesler bitince kapanmıyor, 32 seslik sınırı dolduruyordu. Ayrıca tek seferlik sesler uzaklığa göre kısılmıyor, haritanın her yerinden duyuluyordu.

| Dosya | Değişiklik |
|---|---|
| `FirefighterCharacter.*` | Hortum sınırı yumuşatıldı, küçük eşya ve çalı hortumu tutmaz, "hortum maksimum uzunluk" yazısı kaldırıldı. Yeni gövde, kıyafet ve ekipman bağlandı |
| `Content/FireSimulation/Karakter/` | Yeni: `SK_Itfaiyeci` gövdesi, müdahale ve istasyon kıyafeti, solunum tüpü, yüz maskesi |
| `Tools/karakter/scba_modelleri.py` | Yeni: tüp ve maskeyi üreten Blender programı |
| `FireAudioHelper.*` | İçe aktarılmış sesler kullanılır, her sesin mesafe ayarı vardır. Yangın 20 metreden sonra duyulmaz |
| `Content/FireSimulation/Audio/`, `Tools/sesler/` | 22 ses gerçek kayıtlardan yeniden yapıldı: alev, su, geyik, tilki, kuş, kedi, öksürük, cam, motor, helikopter, dört ortam sesi |
| `FireMissionManager.*` | Her senaryonun ortam sesi var: orman, gece mahallesi, otoyol, fabrika. İstasyonda çok kısık çalar |
| `FireActor.*` | Gerçek alev görüntüleri (üç çeşit), yerde yayılan alçak alev, küçük kıvılcım. Yan yana ateşlerin sesi üst üste binmez. Uzaktaki ateşin sesi durur |
| `FireExtinguisher.cpp` | Su, köpük ve toz gerçek bir hüzme gibi görünür, çarptığı yerde sıçrar |
| `ForestAnimalActor.cpp` | Her hayvan kendi sesini çıkarır. Yanan hayvandaki parlak top yerine küçük gerçek alev |
| `RescueCatActor.cpp` | Kedi gerçekten miyavlar; önceden insan sesi hızlandırılıyordu |
| `WildfireWindController.*` | Helikopter sesi eklendi. Su atışından sonra havada kalan koyu lekeler giderildi |
| `CivilianVictim.cpp`, `ForestAnimalActor.cpp` | Kamera kazazede ve hayvanlara çarpıp sıçramaz |
| `ElectricPanelActor`, `GasValveActor`, `EmergencyMedKitActor`, `EvacuationZone`, `NavigationArrow`, `CivilianVictim`, `ForestAnimalActor` | Nesnelerin üstünde uçan durum yazıları ve tahliye çemberi kaldırıldı |
| `Config/DefaultEngine.ini` | Doku belleği 3000 MB oldu; "doku belleği doldu" uyarısı için |
| `Content/Survival_Character/`, `Content/civilian_girl/` | Doku boyutu üst sınırı 1024 ve 2048 oldu |
| `Content/M5VFXVOL2/`, `Content/Fire_EXP_Vol01_Free/` | Yeni (Fab, ücretsiz): alev ve patlama efektleri |

Durum: Derlendi ve oyunda ekranda denendi (oyuncu olay yerine taşınarak; yol araçla gidilmedi).

- Beş senaryo: uyanma, giyinme, olay yerindeki alevler ve yeni karakter doğru.
- Orman: hortum sınırındayken dönme ve yürüme serbest; en arkadaki ateşlerin yanında su sıkarken dönme çalışıyor.
- Orman kamerası: hayvan ve kazazede düzeltmesinden sonra da kamera karakterin içine giriyordu. Sebep, ateşlerin arasındaki iki kamp çadırıydı. Çadırlar `Lvl_ForestWildfire` içinde arkadaki kayalığın önüne taşındı: (740, 130) yerine (1400, 700) ve (850, -150) yerine (1490, -130). Ardından iki noktada su sıkarak dönüldü, birinde yana ve geri yüründü; kamera mesafesini korudu. Kalan: bazı açılarda ağaç gövdesi görüntünün bir bölümünü kapatıyor.
- Ses listesi (`au.Debug.SoundWaves 1`): istasyonda yalnızca ortam sesi, olay yerinde yangın, su ve hayvan sesleri. Takılı kalan ses yok.
- Apartman: balta ve kazazede taşıma. Kedi: direkten inme.

Denenmeyen: hoparlörden kulakla dinleme, kedinin miyavlaması, helikopter su atışının yeni görüntüsü, fabrikadaki patlamanın yeni görüntüsü, su sıkarken aynı anda yürüme.

## 2026-12-24 (21): Hortumla kendi kendine yürüme hatası, yeni itfaiye merkezi

**Hata:** Hortum eldeyken `W` tuşuna bir kez basınca karakter durmadan yürüyor, yön değiştirmiyordu. Dört yürüyüş animasyonunda "root motion" açıktı, animasyon karakteri kendisi itiyordu.

| Dosya | Değişiklik |
|---|---|
| `Content/Characters/Mannequins/Anims/Rifle/Walk/MF_Rifle_Walk_Fwd, Bwd, Left, Right` | `Enable Root Motion` kapatıldı, `Force Root Lock` açık bırakıldı |
| `Content/FireSimulation/Istasyon/` | Yeni: istasyonun 29 modeli ve 22 malzemesi |
| `Tools/istasyon/istasyon_modelleri.py`, `Tools/istasyon/fbx/` | Yeni: modelleri üreten Blender programı ve çıktıları |
| Beş harita | Eski kutu istasyon kaldırıldı, yenisi kondu. Yolun başı yeni kapının önüne alındı |
| `Lvl_ApartmentFire` | İstasyon, direk, yatak ve araç diğer haritalarla aynı düzene getirildi |
| `FireGearLockerActor.cpp` | Giyinme dolabı, askıdaki ceket ve oksijen tüpü yeni modelleri kullanır. Camgöbeği ışık yumuşak beyaz oldu |
| `FireTruckVehicle.cpp` | Apartmanda araç garajdan düz çıkar. Çapraz durduğu için kapı kasasına takılıyordu |
| `FireMissionManager.cpp`, `MissionPriorityDataAsset.cpp` | "Mavi ışıklı dolap" yazıları "kırmızı kıyafet dolabı" oldu |
| `Content/SocketAndPivot/FireSafety/` | Yeni (Fab, ücretsiz): hortum dolabı, yangın tüpleri, çıkış levhası |

**Yeni merkez:** Tuğla cephe, İTFAİYE tabelası, açık seksiyonel kapı, yan idare binası ve hortum kulesi. Garajda isimli kıyafet dolapları, kurtarma ekipmanı duvarı, hortum rafı, solunum cihazı rafı, bölge haritası, egzoz hortumu, kompresör ve jeneratör. Üst katta üç yatak, soyunma dolapları, nöbet masası, oturma alanı ve korkuluk. Gerçek basamaklı çelik merdiven üst kata çıkar; eskisi döşemeye çarpıyordu.

Haritaların önceki hali: `Yedek_Haritalar/2026-12-24_istasyon_oncesi/` (apartman hariç dört harita).

Durum: Oyunda denenenler:

- Beş haritada hortum elde `W`, `A`, `S`, `D`: her yöne gidiyor, tuş bırakılınca duruyor. Orman, fabrika ve apartmanda kazazede taşırken de doğru.
- Yeni istasyonda orman, apartman, kedi ve fabrika: uyanma, giyinme, direkten inme, araca binme, garajdan düz çıkış.
- Trafik: uyanma, giyinme, direkten inme, merdiven basamaklarında durma.

Kod değişiklikleri derlendi ve oyunda doğrulandı. Denenmeyen: fareyle su sıkarken yürüme.

İstasyondaki yönlendirme ışığı camgöbeğinden sıcak beyaza çevrildi; (22) ile derlendi.

## 2026-12-24 (20): Virajlı yol, gerçekçi daire, duvardan geçmeme, hortum tutuşu, disk temizliği

| Dosya | Değişiklik |
|---|---|
| `KavisliYolActor.*` | Yeni: istasyondan caddeye giden virajlı yol. Asfalt, çizgi, korkuluk, lamba, ağaç ve evleri verilen noktalardan üretir |
| `NavigationArrow.cpp`, `FireMissionManager.*`, `FireSimulationHUD_InGame.cpp` | Araçla yola çıkınca yön okları, ışık sütunu ve hedef işareti kapanır. İstasyonda görünmeye devam eder |
| `FirefighterCharacter.*`, `FireTruckVehicle.cpp` | İtfaiye aracına binme ve inme tuşu `V` oldu. `E` yalnızca kazazede, kapı, şalter ve vana içindir |
| `CivilianVictim.*` | Taşınan kazazede duvardan geçmez, kapıda itfaiyecinin arkasına geçer. Yürürken ayakları zemini izler |
| `FirefighterCharacter.*` | Hortum duvardan geçmez, oyuncunun geçtiği kapılardan dolanır. Lans iki elin arasında durur, durma ve yürüme için iki elle tutuş hareketi var. Su sıkarken gövde nişan yönüne döner |
| `FirefighterCharacter.*`, `FireStationPole.cpp` | Kamera gövdenin içine girince gövde gizlenir. Direkten inerken kamera karakterin arkasında kalır. Kazazede taşırken kamera geri açılır |
| `MissionPriorityDataAsset.cpp` ve menü yazıları | Yön oku anlatan ipuçları ve eski tuş düzeltildi |
| `Content/FireSimulation/Ev/` | Yeni: dairenin duvar, parke, fayans, tavan ve perde malzemeleri |
| `TEMIZLE.bat`, `Tools/temizlik/` | Hiçbir harita ve kodun kullanmadığı 3.081 paket dosyasını (yaklaşık 7,4 GB) onayla siler, sonra oyunu derleyip açar |

**Apartman haritası (kaydedildi):** 34 basit mobilya kaldırıldı. Yerine `Modern_House_V1` paketinden salon, mutfak, yemek masası, yatak odası, banyo, kapı, pencere ve perde kondu. Koridorun iki ucu duvarla kapatıldı, süpürgelik eklendi. Kazazedeler masa ve yatağın üstünden boş zemine alındı. Mutfak yangını ocağa, yatak odası yangını komodine taşındı.

**Proje neden 25 GB:** `Content` 21,8 GB. En büyük pay 4K dokulu Fab paketlerinde: `Modern_House_V1` 8,1 GB, `Mega_Street_Props_Pack` 2,6 GB, `Factory_Pack_V1` 2,1 GB. Derleme önbelleği (`Intermediate`) 3,3 GB; silinirse her derlemede geri gelir.

**Beş harita (kaydedildi, dördünün yedeği `Yedek_Haritalar/2026-12-24_yol_oncesi/`):** İstasyon, itfaiye aracı ve direk 218 m geriye, 60 m yana taşındı. Araya yaklaşık 300 m virajlı yol (`Kavisli_Yol`) kondu. Eski yön okları haritalardan silindi. `Content/FireSimulation/Yol/` içinde çim ve toprak malzemesi var. Görev süreleri değişmedi.

**Temizlik sonucu:** 3.081 dosya silindi, 7,2 GB boşaldı.

**İlk denemeden sonra düzeltilenler (derlendi, oyunda doğrulandı):**

| Dosya | Değişiklik |
|---|---|
| `CivilianVictim.cpp` | Kazazede zemini ararken tavanın üstünden başlamıyor. Apartmanda çatıya çıkıyordu |
| `FireTruckVehicle.*` | Garajdayken araç kamerası üst katta kalmıyor, tavanın altına iniyor |
| `FireSimulationHUD_InGame.cpp` | `V` tuşu da sarı tuş simgesiyle görünüyor |

**Son denemede haritalarda düzeltilenler (kaydedildi):**

| Harita | Değişiklik |
|---|---|
| Beş harita | Çevredeki arazi 2 km genişliğe çıkarıldı. Ufukta siyah şerit görünüyordu. Yeni malzemeler: `Yol/MI_YolCimGenis`, `Yol/MI_YolToprakGenis` |
| `Lvl_ForestWildfire` | İki kazazede kamp çadırlarının üstünde duruyordu, yanlarındaki boş zemine alındı |

Durum: İki derleme de başarılı. Apartmanda oyunda denenenler:

- `V` ile araca binme ve inme, araçla çıkınca yön oklarının kapanması.
- Direkten inerken kameranın karakterin arkasında kalması.
- Hortumun giriş kapısından ve mutfak boşluğundan dolanması, duvardan geçmemesi. İki elle tutuş.
- Taşınan kazazedenin mutfağa duvardan değil boşluktan geçmesi.

Beş haritanın hepsinde denenenler:

- Yataktan kalkma, kıyafet giyme, `V` ile araca binme.
- Virajlı yolu otomatik sürüşle, tam gazda baştan sona geçme. Süre 29-33 saniye. Araç takılmadı.
- Kazazedelerin yerde durması (kedi görevinde kazazede yok).

Denenmeyenler: klavyeyle sürüş, su sıkarken yan yürüyüş, balta savurma, kaza aracından çıkarıp sedyeye taşıma, görevlerin baştan sona oynanışı.

Not: Orman ve apartman haritalarında Unreal düşük bellek uyarısı verdi.

## 2026-12-24 (19): Olay yerine varmadan durum kötüleşmiyor, temizlik betiği

| Dosya | Değişiklik |
|---|---|
| `FireMissionManager.*` | Bina sağlamlığı ve varil basıncı, oyuncu olay yerine varınca değişmeye başlar. Yeni `HasPlayerReachedScene` |
| `CivilianVictim.cpp` | Kazazedenin sağlığı ve bilinci, oyuncu varana kadar düşmez |
| `FireActor.cpp` | Yangın, oyuncu varana kadar yeni eşyalara sıçramaz |
| `TEMIZLE.bat` | Yeni: önbellekleri ve kullanılmayan dosyaları tek tek onay alarak siler |

Temizlikte silinenler: Visual Studio önbelleği, eski derleme yamaları, çökme raporları, eski günlükler, deneme betikleri, içeri aktarılmış modellerin ham dosyaları (`ImportedAssets/Source`) ve kullanılmayan `Emergency_Stretcher` ile `UI_SFX_Free_Pack` paketleri. Menü sesleri `UI/Menu/Sesler` içinde durur, etkilenmedi.

Durum: Derlendi. Oyunda denenenler:

- Apartman: istasyonda 68 saniye geçti, iki kazazedenin sağlığı ve bina sağlamlığı %100 kaldı. Olay yerine varınca düşmeye başladı.
- Fabrika: istasyonda 60 saniye sonra aynı değerler %100.
- Apartman: iki kazazede aynı görevde iki ayrı sedyeye yattı.
- Altı harita temizlikten sonra açıldı. Silinen dosyalarla ilgili hata çıkmadı.

Denenmeyenler: kaza aracından çıkarıp sedyeye taşıma, balta savurma, yangının varıştan önce sıçramaması.

Bilinen sorun: Fabrika paketindeki `T_G_a_s` dokusu eksik. Temizlik betiği bu dosyaya dokunmaz. (23. adımda çözüldü.)

## 2026-12-24 (18): Yatakta uyuma, yataktan kalkma ve gerçek ambulans

| Dosya | Değişiklik |
|---|---|
| `Content/FireSimulation/Animations/AS_YatakUyku_*`, `AS_YatakKalkis_*` | Yeni: nefes alarak uyuma ve yataktan kalkma. Gözünü ovuşturur, doğrulur, kenara oturur, ayağa kalkar. Sol ve sağ sürümü var |
| `FirefighterCharacter.*` | Oyuncu artık yatakta bu hareketlerle yatar ve kalkar. Yatağın boş tarafını oyun kendisi seçer. Kod ortak olduğu için bütün senaryolarda geçerlidir |
| `AmbulanceActor.*` | Yeni: 112 ambulansı, yanıp sönen mavi lambalar ve tekerlekli sedyeler |
| `CivilianVictim.*` | Kazazede ambulans alanına gelince boş sedyeye yürür, kenarına oturur ve uzanır. Boş sedye yoksa eskisi gibi yere yatar |
| `Content/FireSimulation/Models/Ambulans/` | Yeni: ambulansın 112 kaplaması ve sedyenin malzemesi |
| `Tools/ambulans/ambulans_kaplama.py` | Yeni: kaplama resimlerini üreten program |
| `AS_Itfaiyeci_Giyinme`, `AS_Itfaiyeci_BaltaVurma`, `AS_Kazazede_AracKoltuk` | Sağ el ters dönüyordu, düzeltildi. Yatak hareketlerinde sağ ayak da aynı şekilde düzeltildi |

**Haritalar (kaydedildi, yedekler `Yedek_Haritalar/2026-12-24/`)**

| Harita | Değişiklik |
|---|---|
| Beş senaryo | `Ambulans_112` eklendi. Sedye sayısı: orman 2, apartman 2, fabrika 2, kaza 1, kedi 1 (dekor) |
| Orman, apartman, kaza, fabrika | Tahliye alanı sedyelerin önüne taşındı. Yoldaki koni ve yangın musluğu kenara alındı |
| Beş senaryo | İstasyondaki yatak, gerçekçi `SM_Bed` modeliyle değişti. Dört haritada eski yatak duvara gömülüydü |
| Apartman | İstasyondaki dev masa normal boya indi |

Durum: Derlendi. Oyunda denenenler:

- Yatakta uyuma beş senaryoda görüntüyle doğrulandı. Yataktan kalkma kaza, kedi, apartman ve fabrikada çalıştı.
- Sedyeye yatma orman, apartman ve fabrikada birer kazazedeyle çalıştı, çökme olmadı.
- Balta elde görünüyor.

Denenmeyenler: iki kazazedenin aynı görevde iki sedyeye yatması, kaza aracından çıkarıp sedyeye taşıma, balta savurma.

Bilinen sorun: Kazazedelerin sağlığı ve bina sağlamlığı, oyuncu daha istasyondayken düşmeye başlıyor. (19) numaralı kayıtta düzeltildi.

## 2026-12-24 (17): Çökme ve açılış uyarısı düzeltildi

| Dosya | Değişiklik |
|---|---|
| `CivilianVictim.cpp` | Kazazede ambulans alanına taşınınca oyun çöküyordu. Alan, kazazedeyi hareketin ortasında kurtarılmış sayıp itfaiyeci bağlantısını siliyordu; kod bağlantıyı bir satır sonra yine kullanıyordu. Artık önce bağlantı kontrol edilir |
| `Config/DefaultGame.ini` | Açılıştaki `GameFeatureData` uyarısının istediği kayıt eklendi |

Durum: Derleme ve oyun içi test bekliyor.

## 2026-12-24 (16): Sesler, araç içindeki kazazede ve gerçekçi hareketler

**Sesler**

| Dosya | Değişiklik |
|---|---|
| `Content/FireSimulation/Audio/Truck_Siren.wav` | Yeniden üretildi. Eski dosya diğer seslerden 2,5-3 kat yüksek ve cızırtılıydı |
| `Content/FireSimulation/Audio/Station_Alarm.wav` | Yeniden üretildi: yumuşak iki tonlu istasyon uyarısı |
| `Content/FireSimulation/Audio/Gear_*.wav` | Yeni: kumaş, fermuar ve toka sesleri |
| `Content/FireSimulation/Audio/generate_audio_v2.py` | Yeni: bu sesleri üreten program |
| `FireTruckVehicle.*` | Siren araca binince değil, araç istasyondan 15 m uzaklaşınca açılır. Olay yerine yaklaşınca susar, ışıkları yanar. Araç artık diğer seslerin düzeyini bozmaz |
| `ScenarioIntroDirector.cpp` | Tanıtım sırasında siren çalmaz |
| `EvacuationZone.cpp` | Park halindeki ambulansın sireni kaldırıldı. Görevin başından beri sürekli çalıyordu |
| `FireMissionManager.cpp`, `FireStationPole.cpp` | İstasyon alarmı ve telsiz kısıldı |

**Kaza senaryosu**

| Dosya | Değişiklik |
|---|---|
| `Scenarios/TrappedVehicleActor.*`, `CivilianVictim.*` | Kazazede sürücü koltuğunda, direksiyona yığılmış baygın oturur. Kapı kesilmeden çıkarılamaz. Sonra `E` ile kapı dışına çekilip kaldırılır |

**Hareketler**

| Hareket | Dosya |
|---|---|
| Ekipman giyme (8 sn): ceket, fermuar, tüp, kemer, kask, çene kayışı. Tüp ve kask elde görünür | `FireGearLockerActor.*`, `AS_Itfaiyeci_Giyinme` |
| Kapı tekmeleme: `E` basılı, 3 tekme. Kapı her tekmede sarsılır, sonuncuda savrulur | `BreachDoorActor.*` |
| Balta savurma: balta artık elde görünür, darbe balta inince işlenir | `FirefighterCharacter.*`, `AS_Itfaiyeci_BaltaVurma` |
| Kazazedenin yarı bilinçsiz, sendeleyen yürüyüşü | `CivilianVictim.*` |
| Kazazedeyi yerden kaldırma ve yere yatırma. İtfaiyeci eğilir, kazazede diz çöküp uzanır | `CivilianVictim.*`, `FirefighterCharacter.*` |
| Hidrolik kesici, takoz ve akü işinde eğilerek çalışma | `TrappedVehicleActor.cpp` |

- Yeni sınıf `VictimAnimInstance`: kazazede hareketlerini yumuşak geçişle birbirine bağlar.
- Yeni klasör `Content/FireSimulation/Animations/`: `AS_` dosyaları animasyon, `LS_` dosyaları düzenlenebilir kaynak.
- Kazazede taşırken yürüme hızı 300'den 150 cm/sn'ye indi.
- Hareket bitene kadar yürüme ve etkileşim kilitlidir.
- Baltanın menzili düzeltildi. Menzil kameradan ölçüldüğü için balta hedefe yetişmiyordu.
- Kazazede yere tam yerleşince kurtarılmış sayılır.

Durum: Hareketler editörde, bizim karakterlerin üstünde görüntüyle kontrol edildi. Kod derlenmedi ve oyunda denenmedi.

## 2026-12-23 (15): Senaryolara gerçekçi modeller

Beş senaryo tek tek incelendi. Küp, koni ve küreden yapılmış görünümlerin yerine Fab'daki ücretsiz modeller kondu.

**Haritalar (kaydedildi)**

| Harita | Değişiklik |
|---|---|
| `Lvl_ForestWildfire` | Havada duran kutu "dağ" silindi, yerine 12 kayalık kondu. Koni çadırların yerine 2 gerçek çadır. 230 bitki, taşlı dere kenarı ve su malzemesi |
| `Lvl_CatRescue` | Ağacın içine giren ev 10 m geri alındı. Kedinin sahibi ve bir komşu, 3 park etmiş araç, evlere ışık, 90 bitki. Kedinin dalına ağaç kabuğu dokusu |
| `Lvl_ApartmentFire` | Tek katlı kutunun dışına 4 katlı apartman cephesi, balkon ve çatı eklendi. Dairenin içi ve pencereleri aynı. 4 komşu bina, çöp konteyneri, asfalt zemin |
| `Lvl_TrafficAccident` | Kaza yapan araçlar gerçek otomobil oldu. Arkada 6 araçlık kuyruk, emniyet şeridinde 1 araç, eksik lamba ışıkları |
| `Lvl_ChemicalFactory` | Düz duvarların yerine pencereli sanayi duvarları, çelik çatı makasları ve beton zemin. Raf, kutu, masa, kontrol kutusu. Eski duvar kutuları görünmez, çarpışma için duruyor |

**Kod**

| Dosya | Değişiklik |
|---|---|
| `Scenarios/ForestAnimalActor.*` | Animasyonlu erkek ve dişi geyik, tilki, karga. Gerçekçi tavşan bulunamadı: tavşanın yerini yavru geyik aldı. Karga durunca yere konar |
| `Scenarios/RescueCatActor.*` | Beton heykel yerine yürüyen gerçek kedi modeli |
| `CivilianVictim.*` | Robot manken yerine kadın ve erkek sivil |
| `AITrafficVehicleActor.cpp` | Kutu araba yerine 4 otomobil modelinden biri |
| `Scenarios/TrappedVehicleActor.*` | Sıkışan sürücünün aracı gerçek otomobil |
| `Scenarios/WildfireWindController.*` | Kutu helikopter yerine rotoru dönen helikopter |
| `FirefighterCharacter.cpp` | Küre kask yerine gerçek itfaiyeci kaskı |

- Her değişiklikte eski görünüm yedek olarak kodda durur. Fab paketi yoksa oyun onu kullanır.
- Yeni malzemeler: `Content/FireSimulation/Models/Kedi/`, `Content/FireSimulation/Models/Kask/`.
- Haritaların eski hali: `Yedek_Haritalar/2026-12-23/`. Apartman haritasının eski hali GitHub'dadır.
- Yeni Fab paketleri `.gitignore` dosyasına eklendi, GitHub'a gitmez.

Durum: Haritalar editörde görüntüyle kontrol edildi. Kod derlenmedi ve oyunda denenmedi.

## 2026-12-23 (14): Gerçekçi duman ve yanık izi

| Dosya | Değişiklik |
|---|---|
| `Content/FireSimulation/VFX/DumanYanik/` | Yeni: `T_Duman_8x8`, `T_YanikIzi`, `M_Duman`, `M_YanikIzi`, `NS_Duman` |
| `FireActor.cpp`, `.h` | Kapalı duran duman ve yanık izi yeni efektlerle açıldı. Yeni `UpdateSmoke` işlevi |
| `FirefighterCharacter.cpp` | Yanık izi oyuncunun üstüne çıkmaz |
| `FireSimulationHUD_InGame.cpp` | Telsiz kutusunda iki kez yazan "[TELSİZ]" kaldırıldı |
| `Tools/duman_yanik/` | Yeni: resimleri üreten programlar |
| `NASIL_YAPILDI.md` | Yeni: oyunun parçaları ne ile ve nasıl yapıldı |

- Duman yangının büyüklüğüne, yanan maddeye, rüzgâra ve odaya göre değişir. Ayrıntı `NASIL_YAPILDI.md` içinde.
- Yanık izi yangınla büyür ve söndükten sonra kalır.

Durum: Duman efekti orman haritasında editörde denendi, görünüyor. Koda bağlı hali derlenmedi ve oyunda denenmedi.

Editörde ayrıca görüldü: yeni oyun içi ekran çalışıyor ve Türkçe harfler doğru.

## 2026-12-23 (13): Görev sonu ekranları yenilendi

| Dosya | Değişiklik |
|---|---|
| `FireSimulationHUD_InGame.cpp` | Yeni `DrawMissionEndScreen`: başarı ve başarısızlık aynı düzeni kullanır, renkler ana menüyle aynı |
| `FireSimulationHUD.cpp`, `.h` | Eski `DrawCenteredVictoryScreen` ve `DrawCenteredDefeatScreen` silindi |
| `FireMissionManager.cpp` | Başarısızlık nedenleri kısa ve Türkçe harflerle yazıldı |

- Solda sonuçlar: süre, varış, yangın, sivil, hayvan, kedi, sürücü, elektrik, gaz, su. Yalnızca o görevde olanlar görünür.
- Sağda puan, derece, en iyi puan ve yapılan hatalar.
- Düğmeler: Ana menü, Tekrar oyna, Oyundan çık. Başarı ekranına "Tekrar oyna" eklendi.
- Tuşlar: `R` tekrar oynar, `ESC` ana menüye döner. `Enter` başarıda menüye döner, başarısızlıkta görevi yeniden başlatır.
- Zorluk ve ipucu sayısı gösterilmiyor.

Durum: Derlenmedi ve oyunda denenmedi.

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
