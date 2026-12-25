// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireSimGameInstance.h"
#include "FireSimSaveGame.h"
#include "LoadingScreenSubsystem.h"
#include "Scenarios/ScenarioDataAsset.h"
#include "FireAudioHelper.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "TimerManager.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

namespace
{
	const FString FireSimSaveSlot(TEXT("ItfaiyeKayit"));
	constexpr int32 FireSimSaveUserIndex = 0;

	/** Türkçe büyük harf: i ve ı doğru çevrilir */
	FString TurkishUpper(const FString& Text)
	{
		const FString From(TEXT("iıçğöşü"));
		const FString To(TEXT("İIÇĞÖŞÜ"));
		FString Out = Text;
		for (TCHAR& C : Out)
		{
			int32 Index = INDEX_NONE;
			C = From.FindChar(C, Index) ? To[Index] : FChar::ToUpper(C);
		}
		return Out;
	}

	FString LoadingImageFor(EMissionScenario Type)
	{
		switch (Type)
		{
		case EMissionScenario::ForestWildfire:  return TEXT("T_Yukleme_Orman");
		case EMissionScenario::CatRescue:       return TEXT("T_Yukleme_Kedi");
		case EMissionScenario::ApartmentFire:   return TEXT("T_Yukleme_Apartman");
		case EMissionScenario::TrafficAccident: return TEXT("T_Yukleme_Kaza");
		case EMissionScenario::ChemicalFactory: return TEXT("T_Yukleme_Fabrika");
		case EMissionScenario::Training:        return TEXT("T_Yukleme_Egitim");
		default:                                return TEXT("T_Yukleme_Menu");
		}
	}
}

void UFireSimGameInstance::Init()
{
	Super::Init();
	LoadProgress();
	RefreshScenarioCatalog();
}

void UFireSimGameInstance::Shutdown()
{
	MasterVolume = UFireAudioHelper::GetMasterVolume();
	SaveProgress();
	Super::Shutdown();
}

void UFireSimGameInstance::RefreshScenarioCatalog()
{
	RegisteredScenarios.Empty();

	// Ana menü açılırken bu işlevi çağırır; arayüz bir sonraki karede hazırdır
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &UFireSimGameInstance::DecorateMainMenu);
	}

	// 1. Önce diskte oluşturulmuş DataAsset'leri (/Game/FireSimulation/Data/DA_Scenario_*) yüklemeyi dene
	const TArray<FString> AssetPaths = {
		TEXT("/Game/FireSimulation/Data/DA_Scenario_ForestWildfire.DA_Scenario_ForestWildfire"),
		TEXT("/Game/FireSimulation/Data/DA_Scenario_CatRescue.DA_Scenario_CatRescue"),
		TEXT("/Game/FireSimulation/Data/DA_Scenario_ApartmentFire.DA_Scenario_ApartmentFire"),
		TEXT("/Game/FireSimulation/Data/DA_Scenario_TrafficAccident.DA_Scenario_TrafficAccident"),
		TEXT("/Game/FireSimulation/Data/DA_Scenario_ChemicalFactory.DA_Scenario_ChemicalFactory")
	};

	for (const FString& Path : AssetPaths)
	{
		if (UScenarioDataAsset* Loaded = LoadObject<UScenarioDataAsset>(nullptr, *Path))
		{
			RegisteredScenarios.Add(Loaded);
		}
	}

	// 2. Diskte henüz DataAsset yoksa tüm 5 özgün senaryoyu C++ varsayılanlarıyla kaydet (sıfır kırılma garantisi)
	if (RegisteredScenarios.Num() < 5)
	{
		RegisteredScenarios.Empty();

		// SENARYO A: ORMAN YANGINI
		RegisteredScenarios.Add(CreateRuntimeFallbackScenario(
			TEXT("ForestWildfire"),
			EMissionScenario::ForestWildfire,
			TEXT("Orman Yangını — Dağ Yamacı"),
			TEXT("Kızılçam Vadisi — Ormanlık Yamaç & Kamp Alanı"),
			TEXT("Kuvvetli rüzgarla hızla yayılan orman yangını yürüyüş patikasını ve kamp alanını sardı. Yangın hattı kurun, dereden su ikmali yapın ve mahsur kampçıları kurtarın!"),
			TEXT("İpucu: Rüzgar yönüne karşı durup alevlerin önünü kesin. Su azalınca dereye yaklaşın, deponuz kendiliğinden dolar."),
			TEXT("📻 [ORMAN MERKEZ] Kızılçam Vadisi'nde 3. derece orman yangını! Rüzgar doğuya esiyor, kampçılar mahsur!"),
			TEXT("/Game/FireSimulation/Levels/Lvl_ForestWildfire"),
			FLinearColor(1.0f, 0.42f, 0.08f, 1.0f),
			300.0f,
			{
				TEXT("Rüzgarla yayılan orman yangını odaklarını söndür"),
				TEXT("Kamp alanında mahsur kalan yürüyüşçüleri güvenli bölgeye tahliye et"),
				TEXT("Su kaynağından / araçtan su ikmali yap ve hattı koru")
			},
			true, true, false, false, 1.25f, 0.85f,
			FVector(-2600.0f, -1500.0f, 1100.0f),
			FVector(-900.0f, 950.0f, 650.0f),
			FVector(-1200.0f, -350.0f, 260.0f),
			FVector(400.0f, 150.0f, 220.0f)));

		// SENARYO B: AĞAÇTAKİ KEDİYİ KURTARMA
		RegisteredScenarios.Add(CreateRuntimeFallbackScenario(
			TEXT("CatRescue"),
			EMissionScenario::CatRescue,
			TEXT("Ağaçtaki Kediyi Kurtarma"),
			TEXT("Ihlamur Sokak — Mahalle Bahçesi"),
			TEXT("Mahalledeki dev çınar ağacının üst dallarında mahsur kalan korkmuş bir kedi var. İtfaiye aracının teleskopik merdivenini kurup uzatın, tırmanın ve kediyi sahibine güvenle teslim edin."),
			TEXT("İpucu: Aracı ağaca yaklaştırın, [K] ile merdiveni alın ve ağaca yerleştirin. [F] ile tırmanın, [E] ile kediyi kucağınıza alın."),
			TEXT("📻 [MERKEZ] Ihlamur Sokak'ta yüksek ağaçta mahsur kedi ihbarı! Yangın yok, hassas merdiven kurtarması gerekli."),
			TEXT("/Game/FireSimulation/Levels/Lvl_CatRescue"),
			FLinearColor(0.22f, 0.82f, 0.58f, 1.0f),
			240.0f,
			{
				TEXT("İtfaiye aracının teleskopik merdivenini ağaca doğru aç ve uzat"),
				TEXT("Merdivene tırmanıp korkmuş kediyi güvenli şekilde al"),
				TEXT("Merdivenden inip kediyi bekleyen sahibine teslim et")
			},
			true, false, true, false, 0.0f, 0.1f,
			FVector(-1400.0f, -950.0f, 620.0f),
			FVector(-450.0f, 750.0f, 480.0f),
			FVector(-620.0f, -240.0f, 210.0f),
			FVector(250.0f, 0.0f, 380.0f)));

		// SENARYO C: EV / APARTMAN YANGINI (YENİLENMİŞ)
		RegisteredScenarios.Add(CreateRuntimeFallbackScenario(
			TEXT("ApartmentFire"),
			EMissionScenario::ApartmentFire,
			TEXT("Apartman Dairesi Yangını"),
			TEXT("Gül Apartmanı — Yenilenmiş Şehir Sokağı"),
			TEXT("Apartman dairesinde mutfak ve salona yayılan yoğun yangın! Elektrik şalterini ve doğalgaz vanasını kapatın, tüm alevleri söndürün ve iki sivili ambulansa ulaştırın."),
			TEXT("İpucu: İtfaiye merkezinden araçla olay yerine intikal edin, hortumu bağlayın, şalter ve gaz vanasını kapatıp termal kamerayla sivilleri bulun."),
			TEXT("📻 [MERKEZ] Gül Apartmanı'nda daire yangını! Komşular tahliye edildi, içeride 2 sivil mahsur!"),
			TEXT("/Game/FireSimulation/Levels/Lvl_ApartmentFire"),
			FLinearColor(0.96f, 0.30f, 0.18f, 1.0f),
			240.0f,
			{
				TEXT("Ana elektrik şalterini ve doğalgaz vanasını kapat"),
				TEXT("Daire içindeki tüm yangın odaklarını söndür"),
				TEXT("Mahsur 2 sivili ambulansa ulaştır")
			},
			true, true, false, false, 1.0f, 0.15f,
			FVector(-1800.0f, -900.0f, 750.0f),
			FVector(-900.0f, 650.0f, 420.0f),
			FVector(-1250.0f, -150.0f, 260.0f),
			FVector(-200.0f, 0.0f, 160.0f)));

		// SENARYO D: TRAFİK KAZASI & ARAÇ YANGINI
		RegisteredScenarios.Add(CreateRuntimeFallbackScenario(
			TEXT("TrafficAccident"),
			EMissionScenario::TrafficAccident,
			TEXT("Trafik Kazası & Araç Yangını"),
			TEXT("Kuzey Çevre Yolu — Gece Otoyol Kavşağı"),
			TEXT("Zincirleme trafik kazasında motor bölümü alev alan bir otomobilde sürücü sıkıştı! Yangını bastırın, hidrolik kesici ile araç kapısını açın ve sürücüyü ambulansa taşıyın."),
			TEXT("İpucu: Önce yanan motoru söndürün. Kaza aracının yanında [E] basılı tutup adımları tamamlayın, sonra sürücüyü ambulansa taşıyın."),
			TEXT("📻 [112 ACİL] Çevre yolunda alevli trafik kazası! Araç içinde sıkışmış sürücü var, hidrolik kesici gerekli!"),
			TEXT("/Game/FireSimulation/Levels/Lvl_TrafficAccident"),
			FLinearColor(0.20f, 0.68f, 1.0f, 1.0f),
			220.0f,
			{
				TEXT("Kaza yapan araçlardaki motor ve yakıt yangınını söndür"),
				TEXT("Hidrolik kesici ile sıkışmış araç kapısını aç"),
				TEXT("Yaralı sürücüyü güvenli ambulans noktasına taşı")
			},
			true, true, false, true, 0.85f, 0.2f,
			FVector(-1900.0f, -850.0f, 680.0f),
			FVector(-550.0f, 800.0f, 400.0f),
			FVector(-900.0f, -250.0f, 220.0f),
			FVector(150.0f, 0.0f, 110.0f)));

		// SENARYO E: FABRİKA / DEPO KİMYASAL YANGINI
		RegisteredScenarios.Add(CreateRuntimeFallbackScenario(
			TEXT("ChemicalFactory"),
			EMissionScenario::ChemicalFactory,
			TEXT("Fabrika Kimyasal Depo Yangını"),
			TEXT("Organize Sanayi — 4 No'lu Kimyasal Hangar"),
			TEXT("Kimyasal solvent varilleri ve kapalı depo hattında yüksek ısılı yangın ve gaz sızıntısı! Ana gaz ve elektrik hatlarını kesin, kimyasal odakları bastırıp işçileri kurtarın."),
			TEXT("İpucu: SCBA oksijen seviyenizi koruyun, [Ctrl] ile alçaktan ilerleyin, önce gaz vanasını ve şalteri kapatıp varil yangınlarını söndürün."),
			TEXT("📻 [SANAYİ İTFAİYE] 4 No'lu kimyasal hangarda solvent yangını ve zehirli gaz kaçağı! Tam koruma zorunlu!"),
			TEXT("/Game/FireSimulation/Levels/Lvl_ChemicalFactory"),
			FLinearColor(0.88f, 0.72f, 0.12f, 1.0f),
			270.0f,
			{
				TEXT("Ana elektrik panosunu ve kimyasal gaz vanasını kapat"),
				TEXT("Kimyasal varil ve depo hattındaki yangınları söndür"),
				TEXT("İçerideki fabrika işçilerini tahliye bölgesine ulaştır")
			},
			true, true, false, false, 1.35f, 0.1f,
			FVector(-2100.0f, -1100.0f, 820.0f),
			FVector(-600.0f, 900.0f, 460.0f),
			FVector(-1050.0f, -220.0f, 240.0f),
			FVector(250.0f, 0.0f, 160.0f)));
	}

	// EĞİTİM: listede altıncı sıradadır (TrainingIndex)
	RegisteredScenarios.SetNum(TrainingIndex);
	RegisteredScenarios.Add(CreateRuntimeFallbackScenario(
		TEXT("Egitim"),
		EMissionScenario::Training,
		TEXT("Eğitim"),
		TEXT("İtfaiye Eğitim Sahası"),
		TEXT("Eğitmen seni adım adım gezdirir: giyinme, direk, araç, hortum, köpük, elektrik, kapı, kazazede ve merdiven."),
		bTrainingCompleted ? TEXT("Eğitimi istediğin zaman yeniden oynayabilirsin.") : TEXT("Senaryolar eğitim bitince açılır."),
		TEXT(""),
		TEXT("/Game/FireSimulation/Levels/Lvl_Egitim"),
		FLinearColor(1.0f, 0.68f, 0.10f, 1.0f),
		600.0f,
		{ TEXT("Bütün eğitim adımlarını tamamla") },
		true, true, false, false, 0.6f, 0.05f,
		FVector(-22500.0f, -4900.0f, 900.0f),
		FVector(-21000.0f, -4000.0f, 600.0f),
		FVector(-20500.0f, -4900.0f, 300.0f),
		FVector(-18000.0f, -4900.0f, 150.0f)));

	if (!bTrainingCompleted)
	{
		for (int32 i = 0; i < TrainingIndex; ++i)
		{
			if (RegisteredScenarios[i])
			{
				RegisteredScenarios[i]->TacticalHint = FText::FromString(TEXT("KİLİTLİ: Önce eğitimi tamamla. Göreve Başla düğmesi eğitimi açar."));
			}
		}
	}
}

void UFireSimGameInstance::MarkTrainingCompleted()
{
	bTrainingCompleted = true;
	BestScoreByScenario.Add(TEXT("Egitim"), 100);
	SaveProgress();
}

UScenarioDataAsset* UFireSimGameInstance::CreateRuntimeFallbackScenario(
	FName Id,
	EMissionScenario Type,
	const FString& Name,
	const FString& Location,
	const FString& Desc,
	const FString& Hint,
	const FString& Radio,
	const FString& LevelPath,
	const FLinearColor& Accent,
	float TimeLimit,
	const TArray<FString>& Objectives,
	bool bDormitory,
	bool bHasFire,
	bool bHasCat,
	bool bHasTraffic,
	float SmokeMult,
	float WindStr,
	const FVector& CamStart,
	const FVector& CamMid,
	const FVector& CamEnd,
	const FVector& CamTarget)
{
	UScenarioDataAsset* Asset = NewObject<UScenarioDataAsset>(this, Id);
	Asset->ScenarioId = Id;
	Asset->ScenarioType = Type;
	Asset->ScenarioName = FText::FromString(Name);
	Asset->LocationSubtitle = FText::FromString(Location);
	Asset->Description = FText::FromString(Desc);
	Asset->TacticalHint = FText::FromString(Hint);
	Asset->DispatchRadioMessage = FText::FromString(Radio);
	Asset->LevelPackagePath = LevelPath;
	Asset->AccentColor = Accent;
	Asset->DefaultTimeLimitSeconds = TimeLimit;
	Asset->bStartInFireStationDormitory = bDormitory;
	Asset->bHasFireObjectives = bHasFire;
	Asset->bHasCatRescueObjective = bHasCat;
	Asset->bHasVehicleExtricationObjective = bHasTraffic;
	Asset->SmokeDensityMultiplier = SmokeMult;
	Asset->WindStrength = WindStr;
	Asset->CamStartLocation = CamStart;
	Asset->CamMidLocation = CamMid;
	Asset->CamEndLocation = CamEnd;
	Asset->CamFocusTarget = CamTarget;

	for (const FString& Obj : Objectives)
	{
		Asset->ObjectiveList.Add(FText::FromString(Obj));
	}
	return Asset;
}

void UFireSimGameInstance::SelectAndLaunchScenario(UScenarioDataAsset* ScenarioAsset, EMissionDifficulty Difficulty)
{
	// Eğitim bitmeden hangi senaryo seçilirse seçilsin önce eğitim açılır
	if (!bTrainingCompleted && RegisteredScenarios.IsValidIndex(TrainingIndex) && RegisteredScenarios[TrainingIndex])
	{
		ScenarioAsset = RegisteredScenarios[TrainingIndex];
	}
	LaunchScenario(ScenarioAsset, Difficulty);
}

void UFireSimGameInstance::LaunchScenario(UScenarioDataAsset* ScenarioAsset, EMissionDifficulty Difficulty)
{
	if (!ScenarioAsset || !GetWorld())
	{
		return;
	}

	ActiveScenarioAsset = ScenarioAsset;
	SelectedScenarioType = ScenarioAsset->ScenarioType;
	SelectedDifficulty = Difficulty;
	bPlayIntroCinematic = false;

	FString TargetMap = ScenarioAsset->LevelPackagePath;
	if (TargetMap.IsEmpty() && !ScenarioAsset->TargetLevel.IsNull())
	{
		TargetMap = ScenarioAsset->TargetLevel.GetLongPackageName();
	}

	if (!TargetMap.IsEmpty() && FPackageName::DoesPackageExist(TargetMap))
	{
		TravelWithLoadingScreen(TargetMap, ScenarioAsset);
	}
	else
	{
		// Güvenli yedek: harita bulunamazsa mevcut haritaya dön
		TravelWithLoadingScreen(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson"), ScenarioAsset);
	}
}

void UFireSimGameInstance::TravelWithLoadingScreen(const FString& MapPath, const UScenarioDataAsset* ScenarioAsset, const FString& Options)
{
	FLoadingScreenContent Content;
	if (ScenarioAsset)
	{
		Content.Title = TurkishUpper(ScenarioAsset->ScenarioName.ToString());
		Content.Subtitle = ScenarioAsset->LocationSubtitle.ToString();
		Content.ImageName = LoadingImageFor(ScenarioAsset->ScenarioType);
		Content.Tip = ScenarioAsset->ScenarioType == EMissionScenario::Training
			? FString(TEXT("İpucu: Yerdeki oklar ve ışık sütunu seni sıradaki işe götürür."))
			: ScenarioAsset->TacticalHint.ToString();
		if (Content.Tip.StartsWith(TEXT("KİLİTLİ")))
		{
			Content.Tip.Reset();
		}
	}
	else
	{
		Content.Title = TEXT("ANA MENÜ");
		Content.Subtitle = TEXT("İstasyona dönülüyor");
		Content.ImageName = TEXT("T_Yukleme_Menu");
	}
	UGameplayStatics::SetGamePaused(GetWorld(), false);
	ULoadingScreenSubsystem::Travel(this, MapPath, Content, Options);
}

void UFireSimGameInstance::ReturnToMainMenu()
{
	if (!GetWorld())
	{
		return;
	}

	if (!MainMenuLevelPath.IsEmpty() && FPackageName::DoesPackageExist(MainMenuLevelPath))
	{
		TravelWithLoadingScreen(MainMenuLevelPath, nullptr);
	}
	else
	{
		TravelWithLoadingScreen(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson"), nullptr);
	}
}

void UFireSimGameInstance::RecordMissionResult(FName ScenarioId, int32 FinalScore, float ElapsedSeconds)
{
	if (ScenarioId.IsNone()) return;

	if (int32* ExistingScore = BestScoreByScenario.Find(ScenarioId))
	{
		if (FinalScore > *ExistingScore)
		{
			*ExistingScore = FinalScore;
		}
	}
	else
	{
		BestScoreByScenario.Add(ScenarioId, FinalScore);
	}

	if (float* ExistingTime = BestTimeByScenario.Find(ScenarioId))
	{
		if (ElapsedSeconds > 0.1f && ElapsedSeconds < *ExistingTime)
		{
			*ExistingTime = ElapsedSeconds;
		}
	}
	else if (ElapsedSeconds > 0.1f)
	{
		BestTimeByScenario.Add(ScenarioId, ElapsedSeconds);
	}

	MasterVolume = UFireAudioHelper::GetMasterVolume();
	SaveProgress();
}

void UFireSimGameInstance::AddServiceResult(FName ScenarioId, int32 Stars, int32 Score)
{
	int32& Best = StarsByScenario.FindOrAdd(ScenarioId);
	Best = FMath::Max(Best, FMath::Clamp(Stars, 0, 3));
	ServicePointsBeforeMission = ServicePoints;
	ServicePoints += FMath::Max(0, Score);
}

int32 UFireSimGameInstance::GetStars(FName ScenarioId) const
{
	const int32* Stars = StarsByScenario.Find(ScenarioId);
	return Stars ? *Stars : 0;
}

namespace FireRanks
{
	struct FRank { const TCHAR* Name; int32 Start; };
	static const FRank All[] = {
		{ TEXT("İtfaiye Eri"), 0 },
		{ TEXT("İtfaiye Onbaşısı"), 2500 },
		{ TEXT("İtfaiye Çavuşu"), 7000 },
		{ TEXT("İtfaiye Amiri"), 15000 },
		{ TEXT("Grup Amiri"), 30000 },
		{ TEXT("İtfaiye Müdürü"), 60000 }
	};
}

int32 UFireSimGameInstance::GetRankIndex(int32 Points)
{
	int32 Index = 0;
	for (int32 i = 0; i < UE_ARRAY_COUNT(FireRanks::All); ++i)
	{
		if (Points >= FireRanks::All[i].Start) Index = i;
	}
	return Index;
}

FString UFireSimGameInstance::GetRankName(int32 RankIndex)
{
	return FireRanks::All[FMath::Clamp(RankIndex, 0, static_cast<int32>(UE_ARRAY_COUNT(FireRanks::All)) - 1)].Name;
}

int32 UFireSimGameInstance::GetRankStart(int32 RankIndex)
{
	return RankIndex >= 0 && RankIndex < UE_ARRAY_COUNT(FireRanks::All) ? FireRanks::All[RankIndex].Start : -1;
}

float UFireSimGameInstance::GetRankProgress(int32 Points)
{
	const int32 Rank = GetRankIndex(Points);
	const int32 Start = GetRankStart(Rank);
	const int32 Next = GetRankStart(Rank + 1);
	return Next < 0 ? 1.0f : FMath::Clamp(static_cast<float>(Points - Start) / static_cast<float>(Next - Start), 0.0f, 1.0f);
}

void UFireSimGameInstance::DecorateMainMenu()
{
	UWorld* World = GetWorld();
	if (!World) return;

	TArray<UUserWidget*> Menus;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Menus, UUserWidget::StaticClass(), false);
	UTexture2D* StarImage = LoadObject<UTexture2D>(nullptr, TEXT("/Game/FireSimulation/UI/T_Yildiz.T_Yildiz"));
	const FLinearColor Gold(1.0f, 0.60f, 0.06f);
	const FLinearColor Empty(1.0f, 1.0f, 1.0f, 0.16f);

	for (UUserWidget* Menu : Menus)
	{
		UWidgetTree* Tree = Menu && Menu->GetClass()->GetName().StartsWith(TEXT("WBP_AnaMenu")) ? Menu->WidgetTree : nullptr;
		if (!Tree || Tree->FindWidget(TEXT("Rutbe_Ad")))
		{
			continue;
		}

		auto Place = [](UCanvasPanel* Panel, UWidget* Widget, float X, float Y, float W, float H)
		{
			if (UCanvasPanelSlot* Slot = Panel->AddChildToCanvas(Widget))
			{
				Slot->SetPosition(FVector2D(X, Y));
				Slot->SetSize(FVector2D(W, H));
				Slot->SetZOrder(5);
			}
			Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
		};

		// İhbar listesi: her senaryonun sağ altına üç yıldız
		UCanvasPanel* List = Cast<UCanvasPanel>(Tree->FindWidget(TEXT("Panel_Ihbar")));
		for (int32 i = 0; List && StarImage && i < TrainingIndex && RegisteredScenarios.IsValidIndex(i); ++i)
		{
			const UWidget* Button = Tree->FindWidget(FName(*FString::Printf(TEXT("Btn_S%d"), i)));
			const UCanvasPanelSlot* ButtonSlot = Button ? Cast<UCanvasPanelSlot>(Button->Slot) : nullptr;
			if (!ButtonSlot || !RegisteredScenarios[i]) continue;
			const FVector2D Corner = ButtonSlot->GetPosition() + ButtonSlot->GetSize();
			const int32 Stars = GetStars(RegisteredScenarios[i]->ScenarioId);
			for (int32 k = 0; k < 3; ++k)
			{
				UImage* Star = Tree->ConstructWidget<UImage>();
				Star->SetBrushFromTexture(StarImage);
				Star->SetColorAndOpacity(k < Stars ? Gold : Empty);
				Place(List, Star, Corner.X - 92.0f + k * 27.0f, Corner.Y - 36.0f, 25.0f, 25.0f);
			}
		}

		// Sicil: başlık satırının sağında rütbe, puan ve ilerleme çubuğu
		UCanvasPanel* Record = Cast<UCanvasPanel>(Tree->FindWidget(TEXT("Panel_Sicil")));
		const UTextBlock* Sample = Cast<UTextBlock>(Tree->FindWidget(TEXT("Txt_Sicil")));
		if (!Record || !Sample) continue;

		auto AddText = [&](const TCHAR* Name, const FString& Text, int32 Size, const FLinearColor& Color, float X, float Y, float W)
		{
			UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
			FSlateFontInfo Font = Sample->GetFont();
			Font.Size = Size;
			Font.TypefaceFontName = TEXT("Bold");
			Block->SetFont(Font);
			Block->SetText(FText::FromString(Text));
			Block->SetColorAndOpacity(FSlateColor(Color));
			Block->SetJustification(ETextJustify::Right);
			Place(Record, Block, X, Y, W, 40.0f);
		};
		const int32 Rank = GetRankIndex(ServicePoints);
		const int32 Next = GetRankStart(Rank + 1);
		AddText(TEXT("Rutbe_Ad"), GetRankName(Rank), 24, Gold, 370.0f, 14.0f, 378.0f);
		AddText(TEXT("Rutbe_Puan"), Next < 0 ? FString::Printf(TEXT("%d puan"), ServicePoints) : FString::Printf(TEXT("%d / %d puan"), ServicePoints, Next),
			12, FLinearColor(0.60f, 0.66f, 0.76f), 370.0f, 60.0f, 378.0f);

		auto AddBar = [&](float W, const FLinearColor& Color)
		{
			UImage* Bar = Tree->ConstructWidget<UImage>();
			Bar->SetColorAndOpacity(Color);
			Place(Record, Bar, 448.0f, 51.0f, W, 6.0f);
		};
		AddBar(300.0f, Empty);
		AddBar(FMath::Max(2.0f, 300.0f * GetRankProgress(ServicePoints)), Gold);
	}
}

int32 UFireSimGameInstance::GetBestScore(FName ScenarioId) const
{
	if (const int32* Val = BestScoreByScenario.Find(ScenarioId))
	{
		return *Val;
	}
	return 0;
}

float UFireSimGameInstance::GetBestTime(FName ScenarioId) const
{
	if (const float* Val = BestTimeByScenario.Find(ScenarioId))
	{
		return *Val;
	}
	return 0.0f;
}

void UFireSimGameInstance::ApplyUserSettings()
{
	UFireAudioHelper::SetMasterVolume(FMath::Clamp(MasterVolume, 0.0f, 1.0f), GetWorld());

	if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		const int32 Q = FMath::Clamp(GraphicsQualityLevel, 0, 3);
		Settings->SetOverallScalabilityLevel(Q);
		Settings->ApplySettings(false);
	}

	SaveProgress();
}

bool UFireSimGameInstance::SaveProgress()
{
	UFireSimSaveGame* SaveObj = Cast<UFireSimSaveGame>(UGameplayStatics::CreateSaveGameObject(UFireSimSaveGame::StaticClass()));
	if (!SaveObj)
	{
		UE_LOG(LogTemp, Warning, TEXT("FireSimGameInstance: SaveGame nesnesi olusturulamadi."));
		return false;
	}

	SaveObj->BestScoreByScenario = BestScoreByScenario;
	SaveObj->BestTimeByScenario = BestTimeByScenario;
	SaveObj->StarsByScenario = StarsByScenario;
	SaveObj->ServicePoints = ServicePoints;
	SaveObj->MasterVolume = MasterVolume;
	SaveObj->GraphicsQualityLevel = GraphicsQualityLevel;
	SaveObj->MouseSensitivity = MouseSensitivity;
	SaveObj->bTrainingCompleted = bTrainingCompleted;

	const bool bSaved = UGameplayStatics::SaveGameToSlot(SaveObj, FireSimSaveSlot, FireSimSaveUserIndex);
	if (!bSaved)
	{
		UE_LOG(LogTemp, Warning, TEXT("FireSimGameInstance: Kayit slota yazilamadi (%s)."), *FireSimSaveSlot);
	}
	return bSaved;
}

void UFireSimGameInstance::LoadProgress()
{
	if (UGameplayStatics::DoesSaveGameExist(FireSimSaveSlot, FireSimSaveUserIndex))
	{
		if (UFireSimSaveGame* Loaded = Cast<UFireSimSaveGame>(UGameplayStatics::LoadGameFromSlot(FireSimSaveSlot, FireSimSaveUserIndex)))
		{
			BestScoreByScenario = Loaded->BestScoreByScenario;
			BestTimeByScenario = Loaded->BestTimeByScenario;
			StarsByScenario = Loaded->StarsByScenario;
			ServicePoints = Loaded->ServicePoints;
			if (ServicePoints <= 0)
			{
				// Rütbeden önceki kayıt: en iyi puanların toplamından başla
				for (const TPair<FName, int32>& Best : BestScoreByScenario)
				{
					ServicePoints += Best.Key == FName(TEXT("Egitim")) ? 0 : Best.Value;
				}
			}
			ServicePointsBeforeMission = ServicePoints;
			MasterVolume = FMath::Clamp(Loaded->MasterVolume, 0.0f, 1.0f);
			GraphicsQualityLevel = FMath::Clamp(Loaded->GraphicsQualityLevel, 0, 3);
			MouseSensitivity = FMath::Clamp(Loaded->MouseSensitivity, 0.25f, 3.0f);
			bTrainingCompleted = Loaded->bTrainingCompleted;
			UFireAudioHelper::SetMasterVolume(MasterVolume, GetWorld());
			return;
		}
	}

	MasterVolume = UFireAudioHelper::GetMasterVolume();
}

UScenarioDataAsset* UFireSimGameInstance::FindScenarioByMapName(const FString& MapName) const
{
	for (UScenarioDataAsset* Sc : RegisteredScenarios)
	{
		if (!Sc) continue;
		if (!Sc->LevelPackagePath.IsEmpty() && Sc->LevelPackagePath.EndsWith(MapName, ESearchCase::IgnoreCase))
		{
			return Sc;
		}
		if (MapName.Contains(Sc->ScenarioId.ToString(), ESearchCase::IgnoreCase))
		{
			return Sc;
		}
	}
	return nullptr;
}
