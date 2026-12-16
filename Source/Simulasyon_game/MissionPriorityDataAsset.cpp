// Copyright Epic Games, Inc. All Rights Reserved.

#include "MissionPriorityDataAsset.h"

namespace
{
	FPriorityStepDef MakeStep(
		EPriorityTaskType Type,
		const FString& Title,
		const FString& RadioMsg,
		const FString& LocHint,
		float RadioDelay = 6.0f,
		float HighlightDelay = 14.0f,
		float ArrowDelay = 24.0f,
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
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("Güvenli Yaklaşma & Rüzgâr Kontrolü"),
			TEXT("KOMUTAN: Olay yerine güvenli mesafeden yaklaş, rüzgâr yönünü kontrol et ve [R] ile hortumu hazırla!"),
			TEXT("İtfaiye aracını yangının rüzgâr üstü tarafına park et ve [R] ile hortum çek."),
			5.0f, 12.0f, 20.0f, 100, 50));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueAnimals,
			TEXT("Orman Hayvanlarını Güvenli Bölgeye Yönlendir"),
			TEXT("KOMUTAN: Önce can güvenliği! Ormandaki hayvanları [V] ses/siren veya ıslak koridorla güvenli bölgeye yönlendir!"),
			TEXT("Panikleyen hayvanlara yaklaş, [V] ile yönlendirme sinyali ver ve güvenli alana sür."),
			7.0f, 16.0f, 26.0f, 180, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCivilians,
			TEXT("Kampçıları Tahliye Et"),
			TEXT("KOMUTAN: Kamp alanındaki sivilleri [E] ile güvenli tahliye bölgesine taşı!"),
			TEXT("Yaralı kampçılar kamp çadırlarının yanında, yeşil tahliye bölgesine götür."),
			7.0f, 15.0f, 25.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("Yangın Hattı Aç & Orman Yangınını Söndür"),
			TEXT("KOMUTAN: Rüzgâr yönündeki yayılımı durdur! Enerji hattı direklerine dikkat ederek basınçlı SU ile söndür!"),
			TEXT("Alevlerin rüzgâr önündeki kuru çalıları ıslat ve aktif odakları söndür."),
			8.0f, 18.0f, 30.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("Soğutma & Emniyet Kontrolü"),
			TEXT("KOMUTAN: Tüm odaklar söndü, soğutma ve emniyet kontrolü tamamlanıyor!"),
			TEXT("Son kontroller tamamlandı."),
			3.0f, 8.0f, 15.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::CatRescue)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("Olay Yerine Güvenli İntikal"),
			TEXT("KOMUTAN: Mahalle bahçesine ulaş ve aracı dev çınar ağacının yakınına güvenle park et!"),
			TEXT("Yeşil yönlendirme oklarını izleyip çınar ağacının yanına gel."),
			5.0f, 12.0f, 20.0f, 100, 40));

		Steps.Add(MakeStep(
			EPriorityTaskType::RescueCat,
			TEXT("Merdiveni Kur & Ağaçtaki Kediyi Kurtar"),
			TEXT("KOMUTAN: [K] ile merdiveni araçtan indir, ağaca sabitle, [F] ile tırmanıp [E] ile kediyi kurtar!"),
			TEXT("Ağacın gövdesine hizalanıp [K] ile merdiveni kur, kedi üst dallarda."),
			6.0f, 14.0f, 22.0f, 250, 80));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("Emniyet Kontrolü & Teslim"),
			TEXT("KOMUTAN: Kedi güvende, operasyonu tamamla!"),
			TEXT("Tahliye alanında teslim tamamlandı."),
			3.0f, 8.0f, 15.0f, 100, 0));

		return Steps;
	}

	if (Scenario == EMissionScenario::TrafficAccident)
	{
		Steps.Add(MakeStep(
			EPriorityTaskType::EnsureSafetyAndApproach,
			TEXT("Kaza Alanı Güvenliği & Köpük Hazırlığı"),
			TEXT("KOMUTAN: Kaza yerine ulaş, [R] ile hortumu çek ve yakıt yangını için [Q] ile KÖPÜK seç!"),
			TEXT("Aracı kaza alanına güvenli mesafede durdur, [R] hortum + [Q] KÖPÜK."),
			5.0f, 12.0f, 20.0f, 120, 60));

		Steps.Add(MakeStep(
			EPriorityTaskType::ExtinguishFires,
			TEXT("Araç Yakıt Yangınını Köpükle Söndür"),
			TEXT("KOMUTAN: Önce yakıt yangınını KÖPÜK ile söndür — SU sıçratıp alevi büyütür!"),
			TEXT("Yanan araca [Q] ile KÖPÜK seçerek müdahale et."),
			6.0f, 14.0f, 22.0f, 200, 120));

		Steps.Add(MakeStep(
			EPriorityTaskType::VehicleExtrication,
			TEXT("Hidrolik Kesici ile Sürücüyü Kurtar"),
			TEXT("KOMUTAN: Sıkışmış kapıyı [E] basılı tutarak kes ve yaralı sürücüyü güvenli bölgeye taşı!"),
			TEXT("Sıkışmış araç kapısının yanında [E] tuşuna basılı tut."),
			6.0f, 14.0f, 24.0f, 220, 100));

		Steps.Add(MakeStep(
			EPriorityTaskType::CoolingAndSafetyCheck,
			TEXT("Soğutma & Yol Emniyeti"),
			TEXT("KOMUTAN: Alan güvenli, operasyon tamamlanıyor!"),
			TEXT("Tüm kontroller tamamlandı."),
			3.0f, 8.0f, 15.0f, 100, 0));

		return Steps;
	}

	// Genel Bina / Apartman / Mutfak / Elektrik / Gaz / Kimyasal Fabrika Öncelik Sırası
	Steps.Add(MakeStep(
		EPriorityTaskType::EnsureSafetyAndApproach,
		TEXT("1. Kendi Güvenliğini Sağla & Olay Yerine Ulaş"),
		TEXT("KOMUTAN: Güvenli yaklaşma sağla, olay yerine intikal et ve ekipmanını hazırla!"),
		TEXT("Olay yerine intikal et ve itfaiye aracından inip [R] ile hortum çek."),
		6.0f, 14.0f, 24.0f, 100, 50));

	Steps.Add(MakeStep(
		EPriorityTaskType::ShutOffGas,
		TEXT("2. Ana Doğalgaz Vanasını Kapat"),
		TEXT("KOMUTAN: Öncelik doğalgaz! Ana gaz vanasını kapatmadan söndürmek patlama riski taşır!"),
		TEXT("Ana gaz vanası giriş / mutfak hattı yanında — yaklaşıp [E] ile kapat."),
		6.0f, 14.0f, 22.0f, 160, 140));

	Steps.Add(MakeStep(
		EPriorityTaskType::ShutOffElectricity,
		TEXT("3. Ana Elektrik Şalterini Kapat"),
		TEXT("KOMUTAN: Elektriği kapatman gerekiyor! Enerji varken suyla müdahale çarpılma tehlikesi oluşturur!"),
		TEXT("Bina içi ana elektrik panosu giriş holünde — yaklaşıp [E] ile şalteri indir."),
		6.0f, 14.0f, 22.0f, 160, 140));

	Steps.Add(MakeStep(
		EPriorityTaskType::RescueCivilians,
		TEXT("4. Can Kurtarma (Sivilleri Tahliye Et)"),
		TEXT("KOMUTAN: İçerideki sivilleri [E] ile güvenli tahliye bölgesine çıkar! Duman altında [Ctrl] eğil."),
		TEXT("Sivilleri bulup [E] ile omuzla ve dışarıdaki yeşil tahliye alanına bırak."),
		7.0f, 16.0f, 26.0f, 220, 120));

	Steps.Add(MakeStep(
		EPriorityTaskType::ExtinguishFires,
		TEXT("5. Doğru Maddeyle Yangını Söndür"),
		TEXT("KOMUTAN: Yangın sınıfına uygun maddeyi [Q] ile seç (Su/Köpük/Kuru Toz) ve alevleri söndür!"),
		TEXT("Aktif yangın odaklarına uygun söndürme maddesiyle müdahale et."),
		7.0f, 16.0f, 26.0f, 220, 100));

	Steps.Add(MakeStep(
		EPriorityTaskType::CoolingAndSafetyCheck,
		TEXT("6. Soğutma / Emniyet Kontrolü ve Bitirme"),
		TEXT("KOMUTAN: Mükemmel iş! Emniyet ve soğutma kontrolü tamamlandı."),
		TEXT("Tüm kritik hedefler tamamlandı."),
		3.0f, 8.0f, 15.0f, 100, 0));

	return Steps;
}

FString UMissionPriorityDataAsset::GetGuidanceLevelDisplayName(EGuidanceLevel Level)
{
	switch (Level)
	{
	case EGuidanceLevel::Beginner:  return TEXT("YENİ BAŞLAYAN (TAM REHBER)");
	case EGuidanceLevel::Realistic: return TEXT("GERÇEKÇİ (AZ REHBER)");
	case EGuidanceLevel::Expert:    return TEXT("UZMAN (REHBER YOK)");
	default:                        return TEXT("STANDART");
	}
}
