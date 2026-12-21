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
			TEXT("1. Itfaiye Kiyafeti, SCBA ve Kaski Giy"),
			TEXT("KOMUTAN: Orman yangini ihbari! Once kirmizi dolaptan [E] ile kiyafet, SCBA ve kaskini giy, sonra [F] ile direkten in!"),
			TEXT("Kogustaki mavi isikli kirmizi dolaba gidip [E] ile giyin, ardindan [F] ile direkten in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Orman Yangini Bolgesine Ruzgar Ustunden Intikal"),
			TEXT("KOMUTAN: Araca [E] ile bin, yesil oklari takip ederek ormana ulas ve ruzgar ustu tarafa park et!"),
			TEXT("Yesil yonlendirme oklarini takip edip yanginin ruzgar ustu tarafina park et."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueAnimals,
			TEXT("3. Orman Hayvanlarini Guvenli Bolgeye Yonlendir"),
			TEXT("KOMUTAN: Once can guvenligi! Ormandaki hayvanlara yaklasip [H] ile guvenli bolgeye yonlendir!"),
			TEXT("Isikli okun gosterdigi hayvanlara yaklas ve [H] tusuyla guvenli alana yonlendir."),
			5.0f, 12.0f, 18.0f, 180, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("4. Mahsur Kampcilari Tahliye Alanina Tasi"),
			TEXT("KOMUTAN: Kamp cadirlarindaki sivilleri [E] ile omuzla ve yesil tahliye bolgesine tasi!"),
			TEXT("Yarali kampcilar cadirlarin yaninda - [E] ile alip yesil tahliye noktasina gotur."),
			5.0f, 12.0f, 18.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("5. Yangin Hatti Ac & Orman Yanginini Su ile Sondur"),
			TEXT("KOMUTAN: [R] ile hortumu cek, [Q] ile SU sec! Ruzgar yonundeki yayilimi durdur!"),
			TEXT("Kamyondan [R] ile hortum cek, ruzgar ustunden basinc SU ile aktif odaklari sondur."),
			6.0f, 14.0f, 20.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("6. Koz Sogutma & Orman Emniyet Kontrolu"),
			TEXT("KOMUTAN: Tum odaklar sondu, orman sogutma ve emniyet kontrolu tamamlandi!"),
			TEXT("Son kontroller tamamlandi."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::CatRescue)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. Itfaiye Kiyafeti, Kask ve Eldiveni Giy"),
			TEXT("KOMUTAN: Kedi kurtarma ihbari! Once dolaptan [E] ile koruyucu kiyafet ve kaskini giy, sonra [F] ile direkten in!"),
			TEXT("Kogustaki mavi isikli dolaptan [E] ile giyin, ardindan [F] ile garaja in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Mahalle Bahcesindeki Cinar Agacina Intikal"),
			TEXT("KOMUTAN: Araca [E] ile bin, yesil oklari takip ederek dev cinar agacinin yanina park et!"),
			TEXT("Yesil yonlendirme oklarini izleyip cinar agacinin yanina gel."),
			4.0f, 10.0f, 16.0f, 100, 40));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCat,
			TEXT("3. Merdiveni Kur, Tirman & Kediyi Sahibine Teslim Et"),
			TEXT("KOMUTAN: [K] ile merdiveni aractan indir, agaca sabitle, [F] ile tirmanip [E] ile kediyi al!"),
			TEXT("Isikli oku takip et: [K] Merdiven Al -> [K] Agaca Kur -> [F] Tirman -> [E] Kediyi Al -> Sahibine Gotur."),
			5.0f, 11.0f, 18.0f, 250, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("4. Emniyet Kontrolu & Teslim Raporu"),
			TEXT("KOMUTAN: Kedi guvende ve sahibine teslim edildi!"),
			TEXT("Sahibine teslim tamamlandi."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::TrafficAccident)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. Itfaiye Kiyafeti, SCBA ve Kaski Giy"),
			TEXT("KOMUTAN: Otoyol kazasi ve arac yangini! Once dolaptan [E] ile kiyafet, SCBA ve kaskini giy, sonra [F] ile in!"),
			TEXT("Kogustaki mavi isikli dolaptan [E] ile giyin, sonra [F] ile direkten garaja in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Otoyol Kaza Alanina Guvenli Intikal"),
			TEXT("KOMUTAN: Kaza yerine guvenli mesafeden yaklas, aractan [E] ile in ve kopuk mudahalesine hazirlan!"),
			TEXT("Araci kaza alaninin guvenli gerisinde durdur ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 120, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("3. Once Arac Yakit Yanginini AFFF Kopukle Sondur"),
			TEXT("KOMUTAN: Once yakit yanginini bastir! [R] ile hortum cek, [Q] ile KOPUK sec - SU alevi buyutur!"),
			TEXT("Kamyondan [R] ile hortumu cek, [Q] ile KOPUK secip yanan araclara sik."),
			5.0f, 12.0f, 18.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::VehicleExtrication,
			TEXT("4. Araci Sabitle & Hidrolik Kesiciyle Kapiyi Ac"),
			TEXT("KOMUTAN: Sikismis aracin yaninda [E] basili tutarak takoz, aku, cam ve hidrolik kapi kesimini tamamla!"),
			TEXT("Isikli okun gosterdigi sikismis arac kapisinin yaninda [E] tusuna basili tut."),
			5.0f, 12.0f, 18.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("5. Yarali Surucuyu Ambulans Tahliye Alanina Tasi"),
			TEXT("KOMUTAN: Yarali surucuyu [E] ile omuzla ve yesil ambulans tahliye bolgesine tasi!"),
			TEXT("Yarali surucuyu [E] ile al ve yesil isikli tahliye noktasina gotur."),
			5.0f, 12.0f, 18.0f, 200, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("6. Sogutma & Otoyol Emniyet Kontrolu"),
			TEXT("KOMUTAN: Kaza alani guvenli, operasyon tamamlandi!"),
			TEXT("Tum kontroller tamamlandi."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::ChemicalFactory || Scenario == EMissionScenario::WarehouseChemical)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. Itfaiye Kiyafeti, SCBA ve Kaski Giy"),
			TEXT("KOMUTAN: Kimyasal hangar yangini! Zehirli gaz tehlikesi var - once dolaptan [E] ile SCBA ve kiyafetini giy!"),
			TEXT("Kogustaki mavi isikli dolaptan [E] ile tam techizati giy, sonra [F] ile direkten in."),
			3.0f, 8.0f, 12.0f, 100, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Kimyasal Hangara Guvenli Mesafede Intikal"),
			TEXT("KOMUTAN: Kimyasal hangara guvenli mesafede yaklas, aractan [E] ile in!"),
			TEXT("Olay yerine intikal et ve itfaiye aracindan [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("3. Once Hangar Ana Elektrik Panosunu Kapat"),
			TEXT("KOMUTAN: Oncelik elektrik guvenligi! Hangar girisindeki ana elektrik salterini [E] ile indir!"),
			TEXT("Hangar giris sol duvarindaki sari isikli elektrik panosuna gidip [E] ile kes."),
			5.0f, 12.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("4. Sonra Kimyasal Gaz Hattini Vanadan Kapat"),
			TEXT("KOMUTAN: Elektrik kesildi! Simdi BLEVE patlama riskine karsi ana gaz vanasini [E] ile kapat!"),
			TEXT("Turuncu isikli gaz hatti vanasina ilerleyip [E] ile kapat."),
			5.0f, 12.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("5. Hangar Iscilerini Tahliye Alanina Cikar"),
			TEXT("KOMUTAN: Icerideki fabrika iscilerini [E] ile alip disaridaki yesil tahliye bolgesine cikar!"),
			TEXT("Yesil isikli okun gosterdigi iscileri bulup [E] ile disaridaki tahliye alanina tasi."),
			6.0f, 14.0f, 20.0f, 220, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("6. Kimyasal Varilleri Kuru Toz/Kopukle Sondur"),
			TEXT("KOMUTAN: Kimyasal yanginda ASLA SU KULLANMA! [R] hortum cek ve [Q] ile KURU TOZ veya KOPUK sec!"),
			TEXT("Kamyondan [R] ile hortumu cek, [Q] ile KURU TOZ/KOPUK secip yanan varilleri sondur."),
			6.0f, 14.0f, 20.0f, 240, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("7. BLEVE Sogutma & Hangar Emniyet Kontrolu"),
			TEXT("KOMUTAN: Harika mudahale! Hangar sogutma ve emniyet kontrolu tamamlandi."),
			TEXT("Tum kritik hedefler tamamlandi."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::KitchenFire)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. Itfaiye Kiyafeti, SCBA ve Kaski Giy"),
			TEXT("KOMUTAN: Mutfak yag yangini ihbari! Once dolaptan [E] ile kiyafet, SCBA ve kaskini giy, sonra [F] ile in!"),
			TEXT("Kogustaki mavi isikli dolaptan [E] ile giyin, sonra [F] ile direkten garaja in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Mutfak Yangini Adresine Intikal Et"),
			TEXT("KOMUTAN: Yesil yol oklarini takip edip daire onune park et ve [E] ile aractan in!"),
			TEXT("Yesil oklari takip ederek apartman onune park et ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::BreachEntryDoor,
			TEXT("3. Kilitli Daire Kapisini Zorla Ac"),
			TEXT("KOMUTAN: Kapi kapali! Once [T] ile isi testi yap, sonra [E] basili tutarak veya [2] Balta ile kapiyi ac!"),
			TEXT("Turuncu isikli kapiya git: [T] Isi Testi -> [E] Basili Tut veya [2] Balta."),
			4.0f, 10.0f, 16.0f, 160, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("4. Once Ana Elektrik Salterini Kapat"),
			TEXT("KOMUTAN: Once giris holundeki elektrik salterini [E] ile kes!"),
			TEXT("Sari isikli elektrik panosuna gidip [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("5. Sonra Mutfak Dogalgaz Vanasini Kapat"),
			TEXT("KOMUTAN: Ocak beslemesini kesmek icin mutfaktaki dogalgaz vanasini [E] ile kapat!"),
			TEXT("Turuncu isikli dogalgaz vanasina gidip [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("6. Evdeki Sivilleri Guvenle Tahliye Et"),
			TEXT("KOMUTAN: Icerideki sivilleri [E] ile alip yesil tahliye alanina cikar!"),
			TEXT("Yesil isikli okun gosterdigi sivilleri disaridaki tahliye noktasina tasi."),
			6.0f, 13.0f, 20.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("7. Kizgin Yag Yanginini Kopuk/Tozla Sondur"),
			TEXT("KOMUTAN: DIKKAT! Kizgin yag yangininda ASLA SU SIKMA! [R] hortum cek, [Q] ile KOPUK veya KURU TOZ sec!"),
			TEXT("Kamyondan [R] hortum cek, [Q] ile KOPUK veya KURU TOZ secerek ocak yanginini sondur."),
			6.0f, 13.0f, 20.0f, 240, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("8. Sogutma & Mutfak Emniyet Kontrolu"),
			TEXT("KOMUTAN: Mutfak guvenli, operasyon basariyla tamamlandi!"),
			TEXT("Tum kontroller tamamlandi."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::ElectricalFire)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. Itfaiye Kiyafeti, SCBA ve Kaski Giy"),
			TEXT("KOMUTAN: Elektrik pano yangini! Once dolaptan [E] ile koruyucu kiyafet ve kaskini giy, sonra [F] ile in!"),
			TEXT("Kogustaki mavi isikli dolaptan [E] ile giyin, sonra [F] ile garaja in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Elektrik Yangini Olay Yerine Intikal Et"),
			TEXT("KOMUTAN: Olay yerine ulas, aractan [E] ile in ve once enerjiyi kesmeye hazirlan!"),
			TEXT("Yesil oklari takip ederek olay yerine park et ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::BreachEntryDoor,
			TEXT("3. Kilitli Giris Kapisini Zorla Ac"),
			TEXT("KOMUTAN: Kapi kilitli! [T] ile isi testi yapip [E] basili tutarak veya [2] Balta ile kapiyi ac!"),
			TEXT("Turuncu isikli kapiya yaklasip [E] basili tut veya [2] Balta ile kir."),
			4.0f, 10.0f, 16.0f, 160, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("4. KRITIK: Once Ana Elektrik Salterini Kes"),
			TEXT("KOMUTAN: AKIM VAR! Su sikmadan ONCE sari isikli ana elektrik salterini [E] ile kesinlikle kapat!"),
			TEXT("Giris holundeki sari isikli elektrik panosuna gidip [E] ile kes."),
			4.0f, 10.0f, 16.0f, 240, 180));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("5. Tedbir Amacli Dogalgaz Vanasini Kapat"),
			TEXT("KOMUTAN: Enerji kesildi, simdi mutfaktaki dogalgaz vanasini da [E] ile emniyete al!"),
			TEXT("Turuncu isikli dogalgaz vanasini [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 160, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("6. Mahsur Sivilleri Tahliye Et"),
			TEXT("KOMUTAN: Icerideki sivilleri [E] ile alip disaridaki yesil tahliye bolgesine tasi!"),
			TEXT("Yesil isikli okun gosterdigi sivilleri tahliye alanina gotur."),
			6.0f, 13.0f, 20.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("7. Elektrik Yanginini Kuru Toz ile Sondur"),
			TEXT("KOMUTAN: Elektrik yangininda SU CARPILMA YAPAR! [R] hortum cek, [Q] ile KURU TOZ sec!"),
			TEXT("Kamyondan [R] ile hortum cek, [Q] ile KURU TOZ secerek panolari sondur."),
			6.0f, 13.0f, 20.0f, 240, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("8. Emniyet Kontrolu & Operasyonu Bitir"),
			TEXT("KOMUTAN: Elektrik yangini guvenle kontrol altina alindi!"),
			TEXT("Tum kontroller tamamlandi."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::GasLeakEmergency)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. Itfaiye Kiyafeti, SCBA ve Kaski Giy"),
			TEXT("KOMUTAN: Dogalgaz kacagi ve patlama riski! Once dolaptan [E] ile SCBA ve kiyafetini giy, sonra [F] ile in!"),
			TEXT("Kogustaki mavi isikli dolaptan [E] ile tam techizat giy, sonra [F] ile direkten in."),
			3.0f, 8.0f, 12.0f, 100, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Gaz Kacagi Adresine Guvenli Intikal Et"),
			TEXT("KOMUTAN: Araci guvenli mesafeye park et, kivilcim cikarmadan hizla binaya yaklas!"),
			TEXT("Yesil oklari takip edip apartman onune park et ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::BreachEntryDoor,
			TEXT("3. Kilitli Giris Kapisini Zorla Ac"),
			TEXT("KOMUTAN: Kapi kapali! Once [T] ile isi testi yap, sonra [E] basili tutarak kapiyi ac!"),
			TEXT("Turuncu isikli kapiya yaklasip [E] basili tut veya [2] Balta ile ac."),
			4.0f, 10.0f, 16.0f, 160, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("4. KRITIK: Once Ana Dogalgaz Vanasini Kapat"),
			TEXT("KOMUTAN: PATLAMA RISKI! Ilk is mutfaktaki turuncu isikli ANA DOGALGAZ VANASINI [E] ile kapat!"),
			TEXT("Mutfaktaki turuncu isikli dogalgaz vanasina kosup [E] ile kapat."),
			4.0f, 10.0f, 16.0f, 240, 180));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("5. Sonra Ana Elektrik Salterini Kapat"),
			TEXT("KOMUTAN: Gaz kesildi! Kivilcim riskini sifirlamak icin ana elektrik salterini [E] ile indir!"),
			TEXT("Giris holundeki sari isikli elektrik panosunu [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("6. Gazdan Etkilenen Sivilleri Tahliye Et"),
			TEXT("KOMUTAN: Icerideki sivilleri [E] ile alip disaridaki temiz havaya (tahliye alanina) cikar!"),
			TEXT("Yesil isikli okun gosterdigi sivilleri disaridaki tahliye alanina gotur."),
			6.0f, 13.0f, 20.0f, 220, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("7. Alev Odaklarini Kuru Toz/Su ile Sondur"),
			TEXT("KOMUTAN: [R] ile hortumu cek, [Q] ile onerilen maddeyi secip kalan alevleri sondur!"),
			TEXT("Kamyondan [R] ile hortum cekip kirmizi isikli alevleri sondur."),
			6.0f, 13.0f, 20.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("8. Gaz Emniyet Kontrolu & Bitirme"),
			TEXT("KOMUTAN: Patlama tehlikesi sifirlandi, operasyon basariyla tamamlandi!"),
			TEXT("Tum kontroller tamamlandi."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::NightMultiVictim)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EquipTurnoutGear,
			TEXT("1. Itfaiye Kiyafeti, SCBA ve Kaski Giy"),
			TEXT("KOMUTAN: Gece coklu kurtarma ihbari! Once dolaptan [E] ile SCBA, kask feneri ve kiyafetini giy!"),
			TEXT("Kogustaki mavi isikli dolaptan [E] ile giyin, sonra [F] ile direkten in."),
			3.0f, 8.0f, 12.0f, 100, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("2. Gece Olay Yerine Guvenli Intikal Et"),
			TEXT("KOMUTAN: Sirenleri ac, yesil oklari takip ederek apartman onune park et ve [E] ile in!"),
			TEXT("Yesil oklari takip ederek apartman onune park et ve [E] ile in."),
			4.0f, 10.0f, 16.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::BreachEntryDoor,
			TEXT("3. Kilitli Apartman Kapisini Zorla Ac"),
			TEXT("KOMUTAN: Gece operasyonu! Once [T] ile kapi isisini kontrol et, sonra [E] basili tut veya [2] Balta ile ac!"),
			TEXT("Turuncu isikli kapiya yaklas: [T] Isi Testi -> [E] Basili Tut veya [2] Balta."),
			4.0f, 10.0f, 16.0f, 160, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffElectricity,
			TEXT("4. Once Ana Elektrik Salterini Kapat"),
			TEXT("KOMUTAN: Giris holundeki sari isikli elektrik salterini [E] ile kapat!"),
			TEXT("Sari isikli elektrik panosuna gidip [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::ShutOffGas,
			TEXT("5. Sonra Ana Dogalgaz Vanasini Kapat"),
			TEXT("KOMUTAN: Mutfaktaki turuncu isikli dogalgaz vanasini [E] ile kapat!"),
			TEXT("Turuncu isikli dogalgaz vanasini [E] ile kapat."),
			5.0f, 11.0f, 18.0f, 180, 140));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("6. Termal Kamera [3] ile Tum Sivilleri Kurtar"),
			TEXT("KOMUTAN: Karanlikta [3] ile TERMAL KAMERAYI ac! Tum mahsur sivilleri bulup yesil tahliye alanina tasi!"),
			TEXT("[3] Termal Kamerayi kullan, yesil isikli okun gosterdigi tum sivilleri tahliye alanina gotur."),
			5.0f, 12.0f, 18.0f, 260, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("7. Daire Yanginlarini Basinc Su ile Sondur"),
			TEXT("KOMUTAN: Tum canlar guvende! [R] ile hortumu cekip kalan yanginlari sondur!"),
			TEXT("Kamyondan [R] hortum cekip kirmizi isikli yanginlari sondur."),
			6.0f, 13.0f, 20.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("8. Gece Emniyet & Sogutma Kontrolu"),
			TEXT("KOMUTAN: Mukemmel gece kurtarma operasyonu! Tum kontroller tamamlandi."),
			TEXT("Tum kritik hedefler tamamlandi."),
			3.0f, 8.0f, 12.0f, 100, 0));

		return Steps;
	}

	// Apartman Dairesi Yangını (Varsayılan / Senaryo C):
	// 1. Kıyafet/Kask/SCBA Giy -> 2. İntikal -> 3. Kilitli Kapıyı Zorla Aç -> 4. ÖNCE Elektrik -> 5. SONRA Doğalgaz -> 6. Sivilleri Kurtar -> 7. Yangını Söndür -> 8. Emniyet Kontrolü
	Steps.Add(MakeStep(
		EPriorityTaskType::EquipTurnoutGear,
		TEXT("1. Itfaiye Kiyafeti, SCBA ve Kaski Giy"),
		TEXT("KOMUTAN: Gul Apartmani yangin ihbari! Once mavi isikli kirmizi dolaptan [E] ile kiyafet, SCBA ve kaskini giy!"),
		TEXT("Kogustaki mavi isikli kirmizi dolaba git ve [E] ile giyin, sonra [F] ile direkten in."),
		3.0f, 8.0f, 12.0f, 100, 60));

	Steps.Add(MakeStep(
		EPriorityTaskType::EnsureSafetyAndApproach,
		TEXT("2. Gul Apartmanina Guvenli Intikal"),
		TEXT("KOMUTAN: Techizat hazir! Istasyon direginden [F] ile inip itfaiye araciyla Gul Apartmani'na intikal et!"),
		TEXT("Yesil yol oklarini takip ederek apartman onune park et ve [E] ile aractan in."),
		4.0f, 10.0f, 16.0f, 100, 50));

	Steps.Add(MakeStep(
		EPriorityTaskType::BreachEntryDoor,
		TEXT("3. Kilitli Apartman Kapisini Zorla Ac"),
		TEXT("KOMUTAN: Daire kapisi isidan sikismis ve kilitli! Once [T] ile isi kontrolu yap, sonra [E] basili tutarak veya [2] Balta ile kapiyi ac!"),
		TEXT("Turuncu isikli apartman giris kapisina yaklas: [T] Isi Testi -> [E] Basili Tut (veya [2] Balta + Sol Tik)."),
		4.0f, 10.0f, 16.0f, 160, 80));

	Steps.Add(MakeStep(
		EPriorityTaskType::ShutOffElectricity,
		TEXT("4. Once Ana Elektrik Salterini Kapat"),
		TEXT("KOMUTAN: Iceri girdin! ILK ONCELIK ELEKTRIK: Giris holundeki ana elektrik salterini [E] ile indir!"),
		TEXT("Giris holu duvarindaki sari isikli elektrik panosuna gidip [E] ile salteri kapat."),
		5.0f, 11.0f, 18.0f, 180, 140));

	Steps.Add(MakeStep(
		EPriorityTaskType::ShutOffGas,
		TEXT("5. Sonra Ana Dogalgaz Vanasini Kapat"),
		TEXT("KOMUTAN: Elektrik kesildi! Simdi patlama riskini onlemek icin mutfaktaki ANA DOGALGAZ VANASINI [E] ile kapat!"),
		TEXT("Mutfak hattindaki turuncu isikli dogalgaz vanasina gidip [E] ile kapat."),
		5.0f, 11.0f, 18.0f, 180, 140));

	Steps.Add(MakeStep(
		EPriorityTaskType::RescueCivilians,
		TEXT("6. Mahsur Sivilleri Kurtar & Tahliye Et"),
		TEXT("KOMUTAN: Enerji ve gaz kesildi! Icerideki sivilleri [E] ile omuzla ve disaridaki yesil tahliye alanina tasi!"),
		TEXT("Yesil isikli okun gosterdigi sivillere yaklas, [E] ile al ve disaridaki ambulans bolgesine gotur."),
		6.0f, 13.0f, 20.0f, 220, 120));

	Steps.Add(MakeStep(
		EPriorityTaskType::ExtinguishFires,
		TEXT("7. Dogru Maddeyle Yanginlari Sondur"),
		TEXT("KOMUTAN: [R] ile itfaiye aracindan hortumu cek, [Q] ile SU sec ve tum yangin odaklarini sondur!"),
		TEXT("Hortum elinde degilse kamyondan [R] ile cek, ardindan kirmizi isikli alevleri sondur."),
		6.0f, 13.0f, 20.0f, 220, 100));

	Steps.Add(MakeStep(
		EPriorityTaskType::CoolingAndSafetyCheck,
		TEXT("8. Sogutma / Emniyet Kontrolu ve Bitirme"),
		TEXT("KOMUTAN: Mukemmel operasyon! Tum oncelikler ve sogutma kontrolleri tamamlandi."),
		TEXT("Tum kritik hedefler tamamlandi."),
		3.0f, 8.0f, 12.0f, 100, 0));

	return Steps;
}

FString UMissionPriorityDataAsset::GetGuidanceLevelDisplayName(EGuidanceLevel Level)
{
	switch (Level)
	{
	case EGuidanceLevel::Beginner:  return TEXT("TAM REHBER (OK + ISIK)");
	case EGuidanceLevel::Realistic: return TEXT("GERCEKCI (HEDEF ISIGI)");
	case EGuidanceLevel::Expert:    return TEXT("UZMAN (REHBER KAPALI)");
	default:                        return TEXT("STANDART");
	}
}
