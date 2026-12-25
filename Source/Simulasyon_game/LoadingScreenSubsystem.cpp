// Copyright Epic Games, Inc. All Rights Reserved.

#include "LoadingScreenSubsystem.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace LoadingRules
{
	constexpr double OpenSeconds = 0.35;
	constexpr double MinSettleSeconds = 1.3;
	constexpr double MaxSettleSeconds = 7.0;
	constexpr double CloseSeconds = 0.55;
	constexpr int32 SmoothFramesNeeded = 12;
	const FLinearColor Orange(1.0f, 0.36f, 0.04f);
	const FLinearColor Soft(0.80f, 0.83f, 0.88f);
}

/** Bölmeli ilerleme çubuğu */
class SLoadingBar : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLoadingBar) {}
		SLATE_ATTRIBUTE(float, Percent)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Percent = InArgs._Percent;
		SetCanTick(false);
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(560.0, 9.0); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Clip, FSlateWindowElementList& Out,
		int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override
	{
		constexpr int32 Count = 24;
		const FVector2D Size = Geometry.GetLocalSize();
		const float Gap = 4.0f;
		const float Width = (static_cast<float>(Size.X) - Gap * (Count - 1)) / Count;
		const float Filled = FMath::Clamp(Percent.Get(0.0f), 0.0f, 1.0f) * Count;
		const float Alpha = Style.GetColorAndOpacityTint().A;
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		for (int32 i = 0; i < Count; ++i)
		{
			const float On = FMath::Clamp(Filled - i, 0.0f, 1.0f);
			FLinearColor Color = FMath::Lerp(FLinearColor(1.0f, 1.0f, 1.0f, 0.16f), LoadingRules::Orange, On);
			Color.A *= Alpha;
			FSlateDrawElement::MakeBox(Out, Layer,
				Geometry.ToPaintGeometry(FVector2D(Width, Size.Y), FSlateLayoutTransform(FVector2D(i * (Width + Gap), 0.0))),
				White, ESlateDrawEffect::None, Color);
		}
		return Layer;
	}

private:
	TAttribute<float> Percent;
};

class SFireLoadingScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SFireLoadingScreen) {}
	SLATE_END_ARGS()

	float Percent = 0.0f;

	void Construct(const FArguments&, const FLoadingScreenContent& Content, UTexture2D* Texture)
	{
		if (Texture)
		{
			Picture = MakeShared<FSlateImageBrush>(Texture, FVector2D(1920.0, 1080.0));
		}
		SetVisibility(EVisibility::Visible);
		SetCursor(EMouseCursor::None);

		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FLinearColor(0.004f, 0.006f, 0.012f))
			]
			+ SOverlay::Slot()
			[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFill)
				[
					SNew(SImage).Image(Picture.IsValid() ? Picture.Get() : FCoreStyle::Get().GetBrush("NoBrush"))
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72.0f, 52.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("İTFAİYE "))).Font(FCoreStyle::GetDefaultFontStyle("BoldCondensedItalic", 24)).ColorAndOpacity(FLinearColor::White)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("SİMÜLASYONU"))).Font(FCoreStyle::GetDefaultFontStyle("BoldCondensedItalic", 24)).ColorAndOpacity(LoadingRules::Orange)
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(72.0f, 0.0f, 72.0f, 64.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(FText::FromString(Content.Title)).Font(FCoreStyle::GetDefaultFontStyle("BoldCondensedItalic", 54)).ColorAndOpacity(FLinearColor::White)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock).Text(FText::FromString(Content.Subtitle)).Font(FCoreStyle::GetDefaultFontStyle("Regular", 17)).ColorAndOpacity(LoadingRules::Orange)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 26.0f, 0.0f, 0.0f)
				[
					SNew(SBox).MaxDesiredWidth(820.0f)
					[
						SNew(STextBlock).Text(FText::FromString(Content.Tip)).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15)).ColorAndOpacity(LoadingRules::Soft).AutoWrapText(true)
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.0f, 28.0f, 0.0f, 0.0f)
				[
					SNew(SLoadingBar).Percent_Lambda([this]() { return Percent; })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 9.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("Yükleniyor"))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FLinearColor(0.55f, 0.58f, 0.64f))
				]
			]
		];
	}

private:
	TSharedPtr<FSlateImageBrush> Picture;
};

void ULoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ULoadingScreenSubsystem::HandleMapLoaded);
	if (GEngine)
	{
		GEngine->OnTravelFailure().AddUObject(this, &ULoadingScreenSubsystem::HandleTravelFailure);
	}
}

void ULoadingScreenSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	if (GEngine)
	{
		GEngine->OnTravelFailure().RemoveAll(this);
	}
	RemoveScreen();
	Super::Deinitialize();
}

void ULoadingScreenSubsystem::Travel(const UObject* WorldContext, const FString& MapPath, const FLoadingScreenContent& Content, const FString& Options)
{
	UGameInstance* Game = UGameplayStatics::GetGameInstance(WorldContext);
	ULoadingScreenSubsystem* Loader = Game ? Game->GetSubsystem<ULoadingScreenSubsystem>() : nullptr;
	if (Loader && Game->GetGameViewportClient())
	{
		Loader->Begin(MapPath, Content, Options);
	}
	else
	{
		UGameplayStatics::OpenLevel(WorldContext, FName(*MapPath), true, Options);
	}
}

bool ULoadingScreenSubsystem::IsCovering(const UObject* WorldContext)
{
	const UGameInstance* Game = UGameplayStatics::GetGameInstance(WorldContext);
	const ULoadingScreenSubsystem* Loader = Game ? Game->GetSubsystem<ULoadingScreenSubsystem>() : nullptr;
	return Loader && (Loader->Phase == EPhase::Loading || Loader->Phase == EPhase::Settling);
}

void ULoadingScreenSubsystem::Begin(const FString& MapPath, const FLoadingScreenContent& Content, const FString& Options)
{
	// Geçiş sürerken ikinci kez basılan düğme yok sayılır
	if (Phase == EPhase::Opening || Phase == EPhase::Loading)
	{
		return;
	}
	RemoveScreen();
	PendingMap = MapPath;
	PendingOptions = Options;
	Image = Content.ImageName.IsEmpty() ? nullptr
		: LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/FireSimulation/UI/Yukleme/%s.%s"), *Content.ImageName, *Content.ImageName));

	SAssignNew(Screen, SFireLoadingScreen, Content, Image.Get());
	Screen->SetRenderOpacity(0.0f);
	GetGameInstance()->GetGameViewportClient()->AddViewportWidgetContent(Screen.ToSharedRef(), 10000);

	Phase = EPhase::Opening;
	Progress = 0.0f;
	PhaseStart = LastTick = FPlatformTime::Seconds();
}

void ULoadingScreenSubsystem::HandleMapLoaded(UWorld* LoadedWorld)
{
	if (Phase == EPhase::Loading && LoadedWorld && LoadedWorld->GetGameInstance() == GetGameInstance())
	{
		Phase = EPhase::Settling;
		PhaseStart = LastTick = FPlatformTime::Seconds();
		SmoothFrames = 0;
	}
}

void ULoadingScreenSubsystem::HandleTravelFailure(UWorld*, ETravelFailure::Type, const FString&)
{
	RemoveScreen();
}

void ULoadingScreenSubsystem::RemoveScreen()
{
	if (Screen.IsValid())
	{
		if (UGameInstance* Game = GetGameInstance())
		{
			if (UGameViewportClient* Viewport = Game->GetGameViewportClient())
			{
				Viewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
			}
		}
		Screen.Reset();
	}
	Image = nullptr;
	Phase = EPhase::Idle;
}

UWorld* ULoadingScreenSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* Game = IsTemplate() ? nullptr : GetGameInstance();
	return Game ? Game->GetWorld() : nullptr;
}

void ULoadingScreenSubsystem::Tick(float)
{
	if (!Screen.IsValid())
	{
		Phase = EPhase::Idle;
		return;
	}

	// Oyun duraklatılmış olabilir: gerçek zaman kullanılır
	const double Now = FPlatformTime::Seconds();
	const float Step = static_cast<float>(FMath::Min(Now - LastTick, 0.1));
	const double FrameSeconds = Now - LastTick;
	LastTick = Now;
	const double Elapsed = Now - PhaseStart;
	float Target = 0.0f;

	switch (Phase)
	{
	case EPhase::Opening:
		Screen->SetRenderOpacity(static_cast<float>(FMath::Clamp(Elapsed / LoadingRules::OpenSeconds, 0.0, 1.0)));
		Target = 0.4f;
		if (Elapsed > LoadingRules::OpenSeconds + 0.25)
		{
			// Buradan sonra kareler yükleme bitene kadar donar; ekran tam görünür halde kalır
			Phase = EPhase::Loading;
			PhaseStart = Now;
			UGameplayStatics::OpenLevel(GetGameInstance(), FName(*PendingMap), true, PendingOptions);
		}
		break;

	case EPhase::Loading:
		Target = 0.45f;
		if (Elapsed > 60.0)
		{
			RemoveScreen();
			return;
		}
		break;

	case EPhase::Settling:
	{
		// Yeni haritanın ilk kareleri takılır; akıcı olana kadar ekran açık kalır
		SmoothFrames = FrameSeconds < 0.07 ? SmoothFrames + 1 : 0;
		Target = 1.0f;
		const bool bReady = Elapsed > LoadingRules::MinSettleSeconds && SmoothFrames >= LoadingRules::SmoothFramesNeeded && Progress > 0.985f;
		if (bReady || Elapsed > LoadingRules::MaxSettleSeconds)
		{
			Phase = EPhase::Closing;
			PhaseStart = Now;
			Screen->SetVisibility(EVisibility::HitTestInvisible);
		}
		break;
	}

	case EPhase::Closing:
		Target = 1.0f;
		Screen->SetRenderOpacity(static_cast<float>(1.0 - FMath::Clamp(Elapsed / LoadingRules::CloseSeconds, 0.0, 1.0)));
		if (Elapsed >= LoadingRules::CloseSeconds)
		{
			RemoveScreen();
			return;
		}
		break;

	default:
		return;
	}

	Progress = FMath::FInterpConstantTo(Progress, Target, Step, 0.75f);
	Screen->Percent = Progress;
	Screen->Invalidate(EInvalidateWidgetReason::Paint);
}
