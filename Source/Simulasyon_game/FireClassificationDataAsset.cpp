// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireClassificationDataAsset.h"

UFireClassificationDataAsset::UFireClassificationDataAsset()
{
	PopulateDefaultRules();
}

void UFireClassificationDataAsset::PopulateDefaultRules()
{
	FireClassRules.Empty();
	FireClassRules.Add(EFireClass::ClassA_Solid, GetDefaultRuleForClass(EFireClass::ClassA_Solid));
	FireClassRules.Add(EFireClass::ClassB_Liquid, GetDefaultRuleForClass(EFireClass::ClassB_Liquid));
	FireClassRules.Add(EFireClass::ClassC_Electrical, GetDefaultRuleForClass(EFireClass::ClassC_Electrical));
	FireClassRules.Add(EFireClass::ClassC_Gas, GetDefaultRuleForClass(EFireClass::ClassC_Gas));
	FireClassRules.Add(EFireClass::ClassD_MetalChemical, GetDefaultRuleForClass(EFireClass::ClassD_MetalChemical));
	FireClassRules.Add(EFireClass::ClassK_KitchenOil, GetDefaultRuleForClass(EFireClass::ClassK_KitchenOil));
}

FFireClassRule UFireClassificationDataAsset::GetDefaultRuleForClass(EFireClass FireClass)
{
	FFireClassRule Rule;
	Rule.FireClass = FireClass;

	switch (FireClass)
	{
	case EFireClass::ClassA_Solid:
		Rule.DisplayName = FText::FromString(TEXT("Normal Yangın (Sınıf A: Katı Madde)"));
		Rule.ShortCode = TEXT("SINIF A - KATI");
		Rule.SampleDispatchDescription = FText::FromString(TEXT("Orman/çalılık veya ahşap-kumaş kaynaklı katı madde yangını! Basınçlı SU ile etkili söndürme uygulayın."));
		Rule.RecommendedAgent = EExtinguisherAgentType::Water;
		Rule.WaterEffectiveness = 1.50f;
		Rule.FoamEffectiveness = 1.25f;
		Rule.DryChemicalEffectiveness = 1.10f;
		Rule.CO2Effectiveness = 0.75f;
		Rule.bWaterCausesFlareUp = false;
		Rule.bWaterCausesElectrocution = false;
		Rule.bRequiresGasShutoff = false;
		Rule.WrongAgentWarning = TEXT("Sınıf A yangınında en etkili madde SU veya KÖPÜK'tür.");
		break;

	case EFireClass::ClassB_Liquid:
		Rule.DisplayName = FText::FromString(TEXT("Sıvı / Yakıt Yangını (Sınıf B)"));
		Rule.ShortCode = TEXT("SINIF B - SIVI/YAKIT");
		Rule.SampleDispatchDescription = FText::FromString(TEXT("Araç yakıt / yanıcı sıvı yangını! [Q] ile KÖPÜK seçin — SU sıçratır ve alevi büyütür!"));
		Rule.RecommendedAgent = EExtinguisherAgentType::Foam;
		Rule.WaterEffectiveness = 0.0f;
		Rule.FoamEffectiveness = 1.75f;
		Rule.DryChemicalEffectiveness = 1.30f;
		Rule.CO2Effectiveness = 1.10f;
		Rule.bWaterCausesFlareUp = true;
		Rule.FlareUpIntensityBoost = 34.0f;
		Rule.FlareUpSpreadChancePerSec = 0.45f;
		Rule.WrongAgentWarning = TEXT("YANLIŞ MADDE! Sıvı/yakıt yangınına SU sıçratır ve yangını büyütür! [Q] ile KÖPÜK seçin!");
		break;

	case EFireClass::ClassC_Electrical:
		Rule.DisplayName = FText::FromString(TEXT("Elektrik Yangını (Sınıf C/E)"));
		Rule.ShortCode = TEXT("SINIF C/E - ELEKTRİK");
		Rule.SampleDispatchDescription = FText::FromString(TEXT("Trafo / elektrik panosu yangını! Önce ana elektrik şalterini kapatın; enerji varken SU çarpmaya yol açar!"));
		Rule.RecommendedAgent = EExtinguisherAgentType::DryChemicalPowder;
		Rule.WaterEffectiveness = 1.30f; // Enerji kesildikten sonra geçerli
		Rule.FoamEffectiveness = 1.20f;  // Enerji kesildikten sonra geçerli
		Rule.DryChemicalEffectiveness = 1.55f;
		Rule.CO2Effectiveness = 1.65f;
		Rule.bWaterCausesElectrocution = true;
		Rule.ElectrocutionDamagePerSec = 20.0f;
		Rule.WrongAgentWarning = TEXT("ELEKTRİK ÇARPMASI! Enerji kesilmeden SU/KÖPÜK kullanmayın! Önce elektrik şalterini kapatın veya [Q] ile KURU TOZ seçin!");
		break;

	case EFireClass::ClassC_Gas:
		Rule.DisplayName = FText::FromString(TEXT("Gaz Yangını (Doğalgaz / LPG)"));
		Rule.ShortCode = TEXT("GAZ YANGINI");
		Rule.SampleDispatchDescription = FText::FromString(TEXT("Gaz kaçağı kaynaklı yangın! Önce ana doğalgaz vanasını kapatın, aksi halde yeniden tutuşma ve patlama riski oluşur!"));
		Rule.RecommendedAgent = EExtinguisherAgentType::DryChemicalPowder;
		Rule.WaterEffectiveness = 0.90f;
		Rule.FoamEffectiveness = 1.15f;
		Rule.DryChemicalEffectiveness = 1.60f;
		Rule.CO2Effectiveness = 1.25f;
		Rule.bRequiresGasShutoff = true;
		Rule.GasExplosionRiskPerSec = 30.0f;
		Rule.WrongAgentWarning = TEXT("PATLAMA RİSKİ! Önce ana GAZ VANASINI kapatmadan söndürmek gaz birikmesine ve yeniden tutuşmaya yol açar!");
		break;

	case EFireClass::ClassD_MetalChemical:
		Rule.DisplayName = FText::FromString(TEXT("Metal / Kimyasal Yangın (Sınıf D)"));
		Rule.ShortCode = TEXT("SINIF D - KİMYASAL");
		Rule.SampleDispatchDescription = FText::FromString(TEXT("Kimyasal solvent / metal yangını! SU şiddetli reaksiyona yol açar — [Q] ile KURU KİMYEVİ TOZ veya KÖPÜK kullanın!"));
		Rule.RecommendedAgent = EExtinguisherAgentType::DryChemicalPowder;
		Rule.WaterEffectiveness = 0.0f;
		Rule.FoamEffectiveness = 1.10f;
		Rule.DryChemicalEffectiveness = 1.75f;
		Rule.CO2Effectiveness = 0.80f;
		Rule.bWaterCausesFlareUp = true;
		Rule.FlareUpIntensityBoost = 40.0f;
		Rule.FlareUpSpreadChancePerSec = 0.55f;
		Rule.WrongAgentWarning = TEXT("KİMYASAL REAKSİYON! Metal/kimyasal yangına SU sıkmayın! [Q] ile KURU TOZ veya KÖPÜK seçin!");
		break;

	case EFireClass::ClassK_KitchenOil:
		Rule.DisplayName = FText::FromString(TEXT("Mutfak Yağı Yangını (Sınıf F/K)"));
		Rule.ShortCode = TEXT("SINIF F/K - MUTFAK YAĞI");
		Rule.SampleDispatchDescription = FText::FromString(TEXT("Mutfakta kızgın yağ yangını! SU asla kullanmayın (buhar patlaması ve sıçrama yapar) — [Q] ile KÖPÜK veya KURU TOZ kullanın!"));
		Rule.RecommendedAgent = EExtinguisherAgentType::Foam;
		Rule.WaterEffectiveness = 0.0f;
		Rule.FoamEffectiveness = 1.80f;
		Rule.DryChemicalEffectiveness = 1.35f;
		Rule.CO2Effectiveness = 1.00f;
		Rule.bWaterCausesFlareUp = true;
		Rule.FlareUpIntensityBoost = 42.0f;
		Rule.FlareUpSpreadChancePerSec = 0.60f;
		Rule.WrongAgentWarning = TEXT("YAĞ SIÇRAMASI! Mutfak yağı yangınına SU sıkmak alevi patlatıp etrafa yayar! [Q] ile KÖPÜK seçin!");
		break;
	}

	return Rule;
}

FFireClassRule UFireClassificationDataAsset::GetRuleForFireClass(EFireClass FireClass) const
{
	if (const FFireClassRule* Found = FireClassRules.Find(FireClass))
	{
		return *Found;
	}
	return GetDefaultRuleForClass(FireClass);
}

FAgentEvaluationResult UFireClassificationDataAsset::EvaluateFireAgent(
	EFireClass FireClass,
	EExtinguisherAgentType AgentType,
	bool bElectricPowerCut,
	bool bGasValveCut,
	const UFireClassificationDataAsset* OptionalAsset)
{
	const FFireClassRule Rule = OptionalAsset ? OptionalAsset->GetRuleForFireClass(FireClass) : GetDefaultRuleForClass(FireClass);
	FAgentEvaluationResult Result;

	// 1. Elektrik Yangını: Enerji kesilmeden SU veya KÖPÜK kullanımı -> Elektrik çarpması!
	if (Rule.bWaterCausesElectrocution && !bElectricPowerCut &&
		(AgentType == EExtinguisherAgentType::Water || AgentType == EExtinguisherAgentType::Foam))
	{
		Result.ReactionType = EAgentReactionType::Electrocution;
		Result.EffectivenessMultiplier = 0.0f;
		Result.ElectrocutionDamagePerSec = Rule.ElectrocutionDamagePerSec;
		Result.bIsWrongAgentMistake = true;
		Result.FeedbackMessage = Rule.WrongAgentWarning;
		return Result;
	}

	// 2. Gaz Yangını: Ana gaz vanası kapatılmadan söndürme girişimi -> Yeniden tutuşma / patlama riski!
	if (Rule.bRequiresGasShutoff && !bGasValveCut)
	{
		Result.ReactionType = EAgentReactionType::GasReignitionExplosion;
		Result.EffectivenessMultiplier = 0.12f; // Alev bastırılsa bile gaz beslemesi yüzünden sönemez
		Result.GasExplosionRiskPerSec = Rule.GasExplosionRiskPerSec;
		Result.bIsWrongAgentMistake = true;
		Result.FeedbackMessage = Rule.WrongAgentWarning;
		return Result;
	}

	// 3. Sıvı / Mutfak Yağı / Metal-Kimyasal Yangını: SU kullanımı -> Sıçrama ve alev büyümesi!
	if (Rule.bWaterCausesFlareUp && AgentType == EExtinguisherAgentType::Water)
	{
		Result.ReactionType = EAgentReactionType::FlareUpSplash;
		Result.EffectivenessMultiplier = 0.0f;
		Result.FlareUpIntensityPerSec = Rule.FlareUpIntensityBoost;
		Result.SpreadChancePerSec = Rule.FlareUpSpreadChancePerSec;
		Result.bIsWrongAgentMistake = true;
		Result.FeedbackMessage = Rule.WrongAgentWarning;
		return Result;
	}

	// 4. Normal etkili söndürme değerlendirmesi
	float Mult = 1.0f;
	switch (AgentType)
	{
	case EExtinguisherAgentType::Water:             Mult = Rule.WaterEffectiveness; break;
	case EExtinguisherAgentType::Foam:              Mult = Rule.FoamEffectiveness; break;
	case EExtinguisherAgentType::DryChemicalPowder: Mult = Rule.DryChemicalEffectiveness; break;
	case EExtinguisherAgentType::CO2:               Mult = Rule.CO2Effectiveness; break;
	}

	Result.EffectivenessMultiplier = Mult;
	if (Mult <= 0.05f)
	{
		Result.ReactionType = EAgentReactionType::Ineffective;
		Result.bIsWrongAgentMistake = true;
		Result.FeedbackMessage = Rule.WrongAgentWarning;
	}
	else
	{
		Result.ReactionType = EAgentReactionType::Effective;
		Result.bIsWrongAgentMistake = false;
	}

	return Result;
}

FString UFireClassificationDataAsset::GetFireClassShortName(EFireClass FireClass)
{
	return GetDefaultRuleForClass(FireClass).ShortCode;
}

FString UFireClassificationDataAsset::GetAgentShortName(EExtinguisherAgentType AgentType)
{
	switch (AgentType)
	{
	case EExtinguisherAgentType::Water:             return TEXT("SU");
	case EExtinguisherAgentType::Foam:              return TEXT("KÖPÜK (AFFF)");
	case EExtinguisherAgentType::DryChemicalPowder: return TEXT("KURU TOZ");
	case EExtinguisherAgentType::CO2:               return TEXT("CO2");
	default:                                        return TEXT("SU");
	}
}

FString UFireClassificationDataAsset::GetSampleDispatchForClass(EFireClass FireClass)
{
	return GetDefaultRuleForClass(FireClass).SampleDispatchDescription.ToString();
}
