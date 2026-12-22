// Copyright Epic Games, Inc. All Rights Reserved.

#include "MissionPriorityDataAsset.h"

namespace
{
	FPriorityStepDef MakeStep(
		EPriorityTaskType Type,
		const FString& Title,
		const FString& RadioMsg,
		const FString& LocHint,
		float RadioDelay = 5.0f,
		float HighlightDelay = 10.0f,
		float ArrowDelay = 16.0f,
		int32 Bonus = 120,
		int32 Penalty = 100)
	{
		FPriorityStepDef Step;
		Step.TaskType = Type;
		Step.StepTitle = Title;
		Step.RadioReminderText = RadioMsg;
		Step.LocationHintText = LocHint;
		Step.RadioHintDelaySec = RadioDelay;
		Step.HighlightHintDelaySec = HighlightDelay;
		Step.ArrowHintDelaySec = ArrowDelay;
		Step.ProperOrderBonus = Bonus;
		Step.ViolationPenalty = Penalty;
		return Step;
	}
}

TArray<FPriorityStepDef> UMissionPriorityDataAsset::BuildDefaultPriorityStepsForScenario(EMissionScenario Scenario)
{
	TArray<FPriorityStepDef> Steps;

	if (Scenario == EMissionScenario::ForestWildfire)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. İtfaiye Kıyafeti, SCBA ve Kaskı Giy"),
			TEXT("KOMUTAN: Orman yangını ihbarı! Önce kırmızı dolaptan [E] ile kıyafet, SCBA ve kaskını giy, sonra [F] ile direkten in!"),
			TEXT("Koğuştaki mavi ışıklı kırmızı dolaba gidip [E] ile giyin, ardından [F] ile direkten in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Orman Yangını Bölgesine Rüzgâr Üstünden İntikal"),
			TEXT("KOMUTAN: Araca [E] ile bin, yeşil okları takip ederek ormana ulaş ve rüzgâr üstü tarafa park et!"),
			TEXT("Yeşil yönlendirme oklarını takip edip yangının rüzgâr üstü tarafına park et."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueAnimals,
			TEXT("3. Orman Hayvanlarını Güvenli Bölgeye Yönlendir"),
			TEXT("KOMUTAN: Önce can güvenliği! Ormandaki hayvanlara yaklaşıp [H] ile güvenli bölgeye yönlendir!"),
			TEXT("Işıklı okun gösterdiği hayvanlara yaklaş ve [H] tuşuyla güvenli alana yönlendir."),
			5.0f, 12.0f, 18.0f, 180, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("4. Mahsur Kampçıları Tahliye Alanına Taşı"),
			TEXT("KOMUTAN: Kamp çadırlarındaki sivilleri [E] ile omuzla ve yeşil tahliye bölgesine taşı!"),
			TEXT("Yaralı kampçılar çadırların yanında - [E] ile alıp yeşil tahliye noktasına götür."),
			5.0f, 12.0f, 18.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("5. Yangın Hattı Aç & Orman Yangınını Su ile Söndür"),
			TEXT("KOMUTAN: [R] ile hortumu çek, [Q] ile SU seç! Rüzgâr yönündeki yayılımı durdur!"),
			TEXT("Kamyondan [R] ile hortum çek, rüzgâr üstünden basınç SU ile aktif odakları söndür."),
			6.0f, 14.0f, 20.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("6. Köz Soğutma & Orman Emniyet Kontrolü"),
			TEXT("KOMUTAN: Tüm odaklar söndü, orman soğutma ve emniyet kontrolü tamamlandı!"),
			TEXT("Son kontroller tamamlandı."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::CatRescue)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. İtfaiye Kıyafeti, Kask ve Eldiveni Giy"),
			TEXT("KOMUTAN: Kedi kurtarma ihbarı! Önce dolaptan [E] ile koruyucu kıyafet ve kaskını giy, sonra [F] ile direkten in!"),
			TEXT("Koğuştaki mavi ışıklı dolaptan [E] ile giyin, ardından [F] ile garaja in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Mahalle Bahçesindeki Çınar Ağacına İntikal"),
			TEXT("KOMUTAN: Araca [E] ile bin, yeşil okları takip ederek dev çınar ağacının yanına park et!"),
			TEXT("Yeşil yönlendirme oklarını izleyip çınar ağacının yanına gel."),
			4.0f, 10.0f, 16.0f, 100, 40));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCat,
			TEXT("3. Merdiveni Kur, Tırman & Kediyi Sahibine Teslim Et"),
			TEXT("KOMUTAN: [K] ile merdiveni araçtan indir, ağaca sabitle, [F] ile tırmanıp [E] ile kediyi al!"),
			TEXT("Işıklı oku takip et: [K] Merdiven Al -> [K] Ağaca Kur -> [F] Tırman -> [E] Kediyi Al -> Sahibine Götür."),
			5.0f, 11.0f, 18.0f, 250, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("4. Emniyet Kontrolü & Teslim Raporu"),
			TEXT("KOMUTAN: Kedi güvende ve sahibine teslim edildi!"),
			TEXT("Sahibine teslim tamamlandı."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::TrafficAccident)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. İtfaiye Kıyafeti, SCBA ve Kaskı Giy"),
			TEXT("KOMUTAN: Otoyol kazası ve araç yangını! Önce dolaptan [E] ile kıyafet, SCBA ve kaskını giy, sonra [F] ile in!"),
			TEXT("Koğuştaki mavi ışıklı dolaptan [E] ile giyin, sonra [F] ile direkten garaja in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Otoyol Kaza Alanına Güvenli İntikal"),
			TEXT("KOMUTAN: Kaza yerine güvenli mesafeden yaklaş, araçtan [E] ile in ve köpük müdahalesine hazırlan!"),
			TEXT("Aracı kaza alanının güvenli gerisinde durdur ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 120, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("3. Önce Araç Yakıt Yangınını AFFF Köpükle Söndür"),
			TEXT("KOMUTAN: Önce yakıt yangınını bastır! [R] ile hortum çek, [Q] ile KÖPÜK seç - SU alevi büyütür!"),
			TEXT("Kamyondan [R] ile hortumu çek, [Q] ile KÖPÜK seçip yanan araçlara sık."),
			5.0f, 12.0f, 18.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::VehicleExtrication,
			TEXT("4. Aracı Sabitle & Hidrolik Kesiciyle Kapıyı Aç"),
			TEXT("KOMUTAN: Sıkışmış aracın yanında [E] basılı tutarak takoz, akü, cam ve hidrolik kapı kesimini tamamla!"),
			TEXT("Işıklı okun gösterdiği sıkışmış araç kapısının yanında [E] tuşuna basılı tut."),
			5.0f, 12.0f, 18.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("5. Yaralı Sürücüyü Ambulans Tahliye Alanına Taşı"),
			TEXT("KOMUTAN: Yaralı sürücüyü [E] ile omuzla ve yeşil ambulans tahliye bölgesine taşı!"),
			TEXT("Yaralı sürücüyü [E] ile al ve yeşil ışıklı tahliye noktasına götür."),
			5.0f, 12.0f, 18.0f, 200, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("6. Soğutma & Otoyol Emniyet Kontrolü"),
			TEXT("KOMUTAN: Kaza alanı güvenli, operasyon tamamlandı!"),
			TEXT("Tüm kontroller tamamlandı."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::ChemicalFactory || Scenario == EMissionScenario::WarehouseChemical)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. İtfaiye Kıyafeti, SCBA ve Kaskı Giy"),
			TEXT("KOMUTAN: Kimyasal hangar yangını! Zehirli gaz tehlikesi var - önce dolaptan [E] ile SCBA ve kıyafetini giy!"),
			TEXT("Koğuştaki mavi ışıklı dolaptan [E] ile tam teçhizatı giy, sonra [F] ile direkten in."),
			3.0f, 8.0f, 12.0f, 100, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Kimyasal Hangara Güvenli Mesafede İntikal"),
			TEXT("KOMUTAN: Kimyasal hangara güvenli mesafede yaklaş, araçtan [E] ile in!"),
			TEXT("Olay yerine intikal et ve itfaiye aracından [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("3. Önce Hangar Ana Elektrik Panosunu Kapat"),
			TEXT("KOMUTAN: Öncelik elektrik güvenliği! Hangar girişindeki ana elektrik şalterini [E] ile indir!"),
			TEXT("Hangar giriş sol duvarındaki sarı ışıklı elektrik panosuna gidip [E] ile kes."),
			5.0f, 12.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("4. Sonra Kimyasal Gaz Hattını Vanadan Kapat"),
			TEXT("KOMUTAN: Elektrik kesildi! Şimdi BLEVE patlama riskine karşı ana gaz vanasını [E] ile kapat!"),
			TEXT("Turuncu ışıklı gaz hattı vanasına ilerleyip [E] ile kapat."),
			5.0f, 12.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("5. Hangar İşçilerini Tahliye Alanına Çıkar"),
			TEXT("KOMUTAN: İçerideki fabrika işçilerini [E] ile alıp dışarıdaki yeşil tahliye bölgesine çıkar!"),
			TEXT("Yeşil ışıklı okun gösterdiği işçileri bulup [E] ile dışarıdaki tahliye alanına taşı."),
			6.0f, 14.0f, 20.0f, 220, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("6. Kimyasal Varilleri Kuru Toz/Köpükle Söndür"),
			TEXT("KOMUTAN: Kimyasal yangında ASLA SU KULLANMA! [R] hortum çek ve [Q] ile KURU TOZ veya KÖPÜK seç!"),
			TEXT("Kamyondan [R] ile hortumu çek, [Q] ile KURU TOZ/KÖPÜK seçip yanan varilleri söndür."),
			6.0f, 14.0f, 20.0f, 240, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("7. BLEVE Soğutma & Hangar Emniyet Kontrolü"),
			TEXT("KOMUTAN: Harika müdahale! Hangar soğutma ve emniyet kontrolü tamamlandı."),
			TEXT("Tüm kritik hedefler tamamlandı."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::KitchenFire)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. İtfaiye Kıyafeti, SCBA ve Kaskı Giy"),
			TEXT("KOMUTAN: Mutfak yağ yangını ihbarı! Önce dolaptan [E] ile kıyafet, SCBA ve kaskını giy, sonra [F] ile in!"),
			TEXT("Koğuştaki mavi ışıklı dolaptan [E] ile giyin, sonra [F] ile direkten garaja in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Mutfak Yangını Adresine İntikal Et"),
			TEXT("KOMUTAN: Yeşil yol oklarını takip edip daire önüne park et ve [E] ile araçtan in!"),
			TEXT("Yeşil okları takip ederek apartman önüne park et ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::BreachEntryDoor,
			TEXT("3. Kilitli Daire Kapısını Zorla Aç"),
			TEXT("KOMUTAN: Kapı kapalı! Önce [T] ile ısı testi yap, sonra [E] basılı tutarak veya [2] Balta ile kapıyı aç!"),
			TEXT("Turuncu ışıklı kapıya git: [T] Isı Testi -> [E] Basılı Tut veya [2] Balta."),
			4.0f, 10.0f, 16.0f, 160, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("4. Önce Ana Elektrik Şalterini Kapat"),
			TEXT("KOMUTAN: Önce giriş holündeki elektrik şalterini [E] ile kes!"),
			TEXT("Sarı ışıklı elektrik panosuna gidip [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("5. Sonra Mutfak Doğalgaz Vanasını Kapat"),
			TEXT("KOMUTAN: Ocak beslemesini kesmek için mutfaktaki doğalgaz vanasını [E] ile kapat!"),
			TEXT("Turuncu ışıklı doğalgaz vanasına gidip [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("6. Evdeki Sivilleri Güvenle Tahliye Et"),
			TEXT("KOMUTAN: İçerideki sivilleri [E] ile alıp yeşil tahliye alanına çıkar!"),
			TEXT("Yeşil ışıklı okun gösterdiği sivilleri dışarıdaki tahliye noktasına taşı."),
			6.0f, 13.0f, 20.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("7. Kızgın Yağ Yangınını Köpük/Tozla Söndür"),
			TEXT("KOMUTAN: DİKKAT! Kızgın yağ yangınında ASLA SU SIKMA! [R] hortum çek, [Q] ile KÖPÜK veya KURU TOZ seç!"),
			TEXT("Kamyondan [R] hortum çek, [Q] ile KÖPÜK veya KURU TOZ seçerek ocak yangınını söndür."),
			6.0f, 13.0f, 20.0f, 240, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("8. Soğutma & Mutfak Emniyet Kontrolü"),
			TEXT("KOMUTAN: Mutfak güvenli, operasyon başarıyla tamamlandı!"),
			TEXT("Tüm kontroller tamamlandı."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::ElectricalFire)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. İtfaiye Kıyafeti, SCBA ve Kaskı Giy"),
			TEXT("KOMUTAN: Elektrik pano yangını! Önce dolaptan [E] ile koruyucu kıyafet ve kaskını giy, sonra [F] ile in!"),
			TEXT("Koğuştaki mavi ışıklı dolaptan [E] ile giyin, sonra [F] ile garaja in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Elektrik Yangını Olay Yerine İntikal Et"),
			TEXT("KOMUTAN: Olay yerine ulaş, araçtan [E] ile in ve önce enerjiyi kesmeye hazırlan!"),
			TEXT("Yeşil okları takip ederek olay yerine park et ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::BreachEntryDoor,
			TEXT("3. Kilitli Giriş Kapısını Zorla Aç"),
			TEXT("KOMUTAN: Kapı kilitli! [T] ile ısı testi yapıp [E] basılı tutarak veya [2] Balta ile kapıyı aç!"),
			TEXT("Turuncu ışıklı kapıya yaklaşıp [E] basılı tut veya [2] Balta ile kır."),
			4.0f, 10.0f, 16.0f, 160, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("4. KRİTİK: Önce Ana Elektrik Şalterini Kes"),
			TEXT("KOMUTAN: AKIM VAR! Su sıkmadan ÖNCE sarı ışıklı ana elektrik şalterini [E] ile kesinlikle kapat!"),
			TEXT("Giriş holündeki sarı ışıklı elektrik panosuna gidip [E] ile kes."),
			4.0f, 10.0f, 16.0f, 240, 180));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("5. Tedbir Amaçlı Doğalgaz Vanasını Kapat"),
			TEXT("KOMUTAN: Enerji kesildi, şimdi mutfaktaki doğalgaz vanasını da [E] ile emniyete al!"),
			TEXT("Turuncu ışıklı doğalgaz vanasını [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 160, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("6. Mahsur Sivilleri Tahliye Et"),
			TEXT("KOMUTAN: İçerideki sivilleri [E] ile alıp dışarıdaki yeşil tahliye bölgesine taşı!"),
			TEXT("Yeşil ışıklı okun gösterdiği sivilleri tahliye alanına götür."),
			6.0f, 13.0f, 20.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("7. Elektrik Yangınını Kuru Toz ile Söndür"),
			TEXT("KOMUTAN: Elektrik yangınında SU ÇARPILMA YAPAR! [R] hortum çek, [Q] ile KURU TOZ seç!"),
			TEXT("Kamyondan [R] ile hortum çek, [Q] ile KURU TOZ seçerek panoları söndür."),
			6.0f, 13.0f, 20.0f, 240, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("8. Emniyet Kontrolü & Operasyonu Bitir"),
			TEXT("KOMUTAN: Elektrik yangını güvenle kontrol altına alındı!"),
			TEXT("Tüm kontroller tamamlandı."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::GasLeakEmergency)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. İtfaiye Kıyafeti, SCBA ve Kaskı Giy"),
			TEXT("KOMUTAN: Doğalgaz kaçağı ve patlama riski! Önce dolaptan [E] ile SCBA ve kıyafetini giy, sonra [F] ile in!"),
			TEXT("Koğuştaki mavi ışıklı dolaptan [E] ile tam teçhizat giy, sonra [F] ile direkten in."),
			3.0f, 8.0f, 12.0f, 100, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Gaz Kaçağı Adresine Güvenli İntikal Et"),
			TEXT("KOMUTAN: Aracı güvenli mesafeye park et, kıvılcım çıkarmadan hızla binaya yaklaş!"),
			TEXT("Yeşil okları takip edip apartman önüne park et ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::BreachEntryDoor,
			TEXT("3. Kilitli Giriş Kapısını Zorla Aç"),
			TEXT("KOMUTAN: Kapı kapalı! Önce [T] ile ısı testi yap, sonra [E] basılı tutarak kapıyı aç!"),
			TEXT("Turuncu ışıklı kapıya yaklaşıp [E] basılı tut veya [2] Balta ile aç."),
			4.0f, 10.0f, 16.0f, 160, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("4. KRİTİK: Önce Ana Doğalgaz Vanasını Kapat"),
			TEXT("KOMUTAN: PATLAMA RİSKİ! İlk iş mutfaktaki turuncu ışıklı ANA DOĞALGAZ VANASINI [E] ile kapat!"),
			TEXT("Mutfaktaki turuncu ışıklı doğalgaz vanasına koşup [E] ile kapat."),
			4.0f, 10.0f, 16.0f, 240, 180));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("5. Sonra Ana Elektrik Şalterini Kapat"),
			TEXT("KOMUTAN: Gaz kesildi! Kıvılcım riskini sıfırlamak için ana elektrik şalterini [E] ile indir!"),
			TEXT("Giriş holündeki sarı ışıklı elektrik panosunu [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("6. Gazdan Etkilenen Sivilleri Tahliye Et"),
			TEXT("KOMUTAN: İçerideki sivilleri [E] ile alıp dışarıdaki temiz havaya (tahliye alanına) çıkar!"),
			TEXT("Yeşil ışıklı okun gösterdiği sivilleri dışarıdaki tahliye alanına götür."),
			6.0f, 13.0f, 20.0f, 220, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("7. Alev Odaklarını Kuru Toz/Su ile Söndür"),
			TEXT("KOMUTAN: [R] ile hortumu çek, [Q] ile önerilen maddeyi seçip kalan alevleri söndür!"),
			TEXT("Kamyondan [R] ile hortum çekip kırmızı ışıklı alevleri söndür."),
			6.0f, 13.0f, 20.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("8. Gaz Emniyet Kontrolü & Bitirme"),
			TEXT("KOMUTAN: Patlama tehlikesi sıfırlandı, operasyon başarıyla tamamlandı!"),
			TEXT("Tüm kontroller tamamlandı."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::NightMultiVictim)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. İtfaiye Kıyafeti, SCBA ve Kaskı Giy"),
			TEXT("KOMUTAN: Gece çoklu kurtarma ihbarı! Önce dolaptan [E] ile SCBA, kask feneri ve kıyafetini giy!"),
			TEXT("Koğuştaki mavi ışıklı dolaptan [E] ile giyin, sonra [F] ile direkten in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Gece Olay Yerine Güvenli İntikal Et"),
			TEXT("KOMUTAN: Sirenleri aç, yeşil okları takip ederek apartman önüne park et ve [E] ile in!"),
			TEXT("Yeşil okları takip ederek apartman önüne park et ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::BreachEntryDoor,
			TEXT("3. Kilitli Apartman Kapısını Zorla Aç"),
			TEXT("KOMUTAN: Gece operasyonu! Önce [T] ile kapı ısısını kontrol et, sonra [E] basılı tut veya [2] Balta ile aç!"),
			TEXT("Turuncu ışıklı kapıya yaklaş: [T] Isı Testi -> [E] Basılı Tut veya [2] Balta."),
			4.0f, 10.0f, 16.0f, 160, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("4. Önce Ana Elektrik Şalterini Kapat"),
			TEXT("KOMUTAN: Giriş holündeki sarı ışıklı elektrik şalterini [E] ile kapat!"),
			TEXT("Sarı ışıklı elektrik panosuna gidip [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("5. Sonra Ana Doğalgaz Vanasını Kapat"),
			TEXT("KOMUTAN: Mutfaktaki turuncu ışıklı doğalgaz vanasını [E] ile kapat!"),
			TEXT("Turuncu ışıklı doğalgaz vanasını [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("6. Termal Kamera [3] ile Tüm Sivilleri Kurtar"),
			TEXT("KOMUTAN: Karanlıkta [3] ile TERMAL KAMERAYI aç! Tüm mahsur sivilleri bulup yeşil tahliye alanına taşı!"),
			TEXT("[3] Termal Kamerayı kullan, yeşil ışıklı okun gösterdiği tüm sivilleri tahliye alanına götür."),
			5.0f, 12.0f, 18.0f, 260, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("7. Daire Yangınlarını Basınç Su ile Söndür"),
			TEXT("KOMUTAN: Tüm canlar güvende! [R] ile hortumu çekip kalan yangınları söndür!"),
			TEXT("Kamyondan [R] hortum çekip kırmızı ışıklı yangınları söndür."),
			6.0f, 13.0f, 20.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("8. Gece Emniyet & Soğutma Kontrolü"),
			TEXT("KOMUTAN: Mükemmel gece kurtarma operasyonu! Tüm kontroller tamamlandı."),
			TEXT("Tüm kritik hedefler tamamlandı."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	// Apartman Dairesi Yangını (Varsayılan / Senaryo C):
	// 1. Kıyafet/Kask/SCBA Giy -> 2. İntikal -> 3. Kilitli Kapıyı Zorla Aç -> 4. ÖNCE Elektrik -> 5. SONRA Doğalgaz -> 6. Sivilleri Kurtar -> 7. Yangını Söndür -> 8. Emniyet Kontrolü
	Steps.Add(MakeStep(
		EPriorityTaskType::EquipTurnoutGear,
		TEXT("1. İtfaiye Kıyafeti, SCBA ve Kaskı Giy"),
		TEXT("KOMUTAN: Gül Apartmanı yangın ihbarı! Önce mavi ışıklı kırmızı dolaptan [E] ile kıyafet, SCBA ve kaskını giy!"),
		TEXT("Koğuştaki mavi ışıklı kırmızı dolaba git ve [E] ile giyin, sonra [F] ile direkten in."),
		3.0f, 8.0f, 12.0f, 100, 60));

	Steps.Add(MakeStep(
		EPriorityTaskType::EnsureSafetyAndApproach,
		TEXT("2. Gül Apartmanına Güvenli İntikal"),
		TEXT("KOMUTAN: Teçhizat hazır! İstasyon direğinden [F] ile inip itfaiye aracıyla Gül Apartmanı'na intikal et!"),
		TEXT("Yeşil yol oklarını takip ederek apartman önüne park et ve [E] ile araçtan in."),
		4.0f, 10.0f, 16.0f, 100, 50));

	Steps.Add(MakeStep(
		EPriorityTaskType::BreachEntryDoor,
		TEXT("3. Kilitli Apartman Kapısını Zorla Aç"),
		TEXT("KOMUTAN: Daire kapısı ısıdan sıkışmış ve kilitli! Önce [T] ile ısı kontrolü yap, sonra [E] basılı tutarak veya [2] Balta ile kapıyı aç!"),
		TEXT("Turuncu ışıklı apartman giriş kapısına yaklaş: [T] Isı Testi -> [E] Basılı Tut (veya [2] Balta + Sol Tık)."),
		4.0f, 10.0f, 16.0f, 160, 80));

	Steps.Add(MakeStep(
		EPriorityTaskType::ShutOffElectricity,
		TEXT("4. Önce Ana Elektrik Şalterini Kapat"),
		TEXT("KOMUTAN: İçeri girdin! İLK ÖNCELİK ELEKTRİK: Giriş holündeki ana elektrik şalterini [E] ile indir!"),
		TEXT("Giriş holü duvarındaki sarı ışıklı elektrik panosuna gidip [E] ile şalteri kapat."),
		5.0f, 11.0f, 18.0f, 180, 140));

	Steps.Add(MakeStep(
		EPriorityTaskType::ShutOffGas,
		TEXT("5. Sonra Ana Doğalgaz Vanasını Kapat"),
		TEXT("KOMUTAN: Elektrik kesildi! Şimdi patlama riskini önlemek için mutfaktaki ANA DOĞALGAZ VANASINI [E] ile kapat!"),
		TEXT("Mutfak hattındaki turuncu ışıklı doğalgaz vanasına gidip [E] ile kapat."),
		5.0f, 11.0f, 18.0f, 180, 140));

	Steps.Add(MakeStep(
		EPriorityTaskType::RescueCivilians,
		TEXT("6. Mahsur Sivilleri Kurtar & Tahliye Et"),
		TEXT("KOMUTAN: Enerji ve gaz kesildi! İçerideki sivilleri [E] ile omuzla ve dışarıdaki yeşil tahliye alanına taşı!"),
		TEXT("Yeşil ışıklı okun gösterdiği sivillere yaklaş, [E] ile al ve dışarıdaki ambulans bölgesine götür."),
		6.0f, 13.0f, 20.0f, 220, 120));

	Steps.Add(MakeStep(
		EPriorityTaskType::ExtinguishFires,
		TEXT("7. Doğru Maddeyle Yangınları Söndür"),
		TEXT("KOMUTAN: [R] ile itfaiye aracından hortumu çek, [Q] ile SU seç ve tüm yangın odaklarını söndür!"),
		TEXT("Hortum elinde değilse kamyondan [R] ile çek, ardından kırmızı ışıklı alevleri söndür."),
		6.0f, 13.0f, 20.0f, 220, 100));

	Steps.Add(MakeStep(
		EPriorityTaskType::CoolingAndSafetyCheck,
		TEXT("8. Soğutma / Emniyet Kontrolü ve Bitirme"),
		TEXT("KOMUTAN: Mükemmel operasyon! Tüm öncelikler ve soğutma kontrolleri tamamlandı."),
		TEXT("Tüm kritik hedefler tamamlandı."),
		3.0f, 8.0f, 12.0f, 100, 0));

	return Steps;
}

FString UMissionPriorityDataAsset::GetGuidanceLevelDisplayName(EGuidanceLevel Level)
{
	switch (Level)
	{
	case EGuidanceLevel::Beginner:  return TEXT("TAM REHBER (OK + IŞIK)");
	case EGuidanceLevel::Realistic: return TEXT("GERÇEKÇİ (HEDEF IŞIĞI)");
	case EGuidanceLevel::Expert:    return TEXT("UZMAN (REHBER KAPALI)");
	default:                        return TEXT("STANDART");
	}
}
