// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireSimulationHUD.h"
#include "FireMissionManager.h"
#include "FireSimGameInstance.h"
#include "Scenarios/ScenarioDataAsset.h"
#include "Scenarios/ScenarioIntroDirector.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

/**
 * Ana menü WBP_AnaMenu arayüzüdür. Bu ekran yalnızca arayüz yüklenene kadar görünen siyah perdedir.
 */
void AFireSimulationHUD::DrawMenuCurtain()
{
	if (!Canvas || !GetWorld()) return;
	DrawRect(FLinearColor::Black, 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);

	// Menü durumu başka bir haritada açıldıysa gerçek ana menüye geç
	if (!UGameplayStatics::GetCurrentLevelName(GetWorld(), true).Equals(TEXT("Lvl_MainMenu"), ESearchCase::IgnoreCase))
	{
		if (!bMenuRequested)
		{
			bMenuRequested = true;
			GoToMainMenu();
		}
		return;
	}

	// Sahnedeki menü yönetmeni arayüzü açamadıysa burada aç
	MenuWaitSeconds += FMath::Min(GetWorld()->GetDeltaSeconds(), 0.1f);
	APlayerController* PC = GetOwningPlayerController();
	if (MenuWaitSeconds < 2.0f || bMenuRequested || !PC)
	{
		return;
	}
	bMenuRequested = true;
	if (UClass* MenuClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/FireSimulation/UI/Menu/WBP_AnaMenu.WBP_AnaMenu_C")))
	{
		if (UUserWidget* Menu = CreateWidget<UUserWidget>(PC, MenuClass))
		{
			Menu->AddToViewport(10);
			PC->bShowMouseCursor = true;
			PC->SetInputMode(FInputModeGameAndUI());
			bShowHUD = false;
		}
	}
}

void AFireSimulationHUD::DrawIntroCinematicOverlay(AFireMissionManager* Manager)
{
	if (!Canvas || !GetWorld()) return;

	UFont* LargeFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : LargeFont;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : MedFont;
	if (!MedFont) return;

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	const float BarH = H * 0.11f;

	// Sinematik 21:9 letterbox siyah şeritler
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.96f), 0.0f, 0.0f, W, BarH);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.96f), 0.0f, H - BarH, W, BarH);

	AScenarioIntroDirector* Director = nullptr;
	for (TActorIterator<AScenarioIntroDirector> It(GetWorld()); It; ++It)
	{
		Director = *It;
		break;
	}

	const FString Title = Director ? Director->DisplayTitle : (Manager ? Manager->GetScenarioDisplayName() : TEXT("OPERASYON BASLIYOR"));
	const FString Sub = Director ? Director->DisplaySubtitle : TEXT("Olay Yeri Intikali");
	const float Elapsed = Director ? Director->ElapsedTime : 2.0f;
	const float Total = Director ? Director->DurationSeconds : 10.0f;

	// Yumuşak fade-in / fade-out başlık görünürlüğü
	float TextAlpha = 1.0f;
	if (Elapsed < 1.0f) TextAlpha = FMath::Clamp(Elapsed, 0.0f, 1.0f);
	else if (Elapsed > Total - 1.2f) TextAlpha = FMath::Clamp((Total - Elapsed) / 1.2f, 0.0f, 1.0f);

	const float PadX = 54.0f;
	const float TextY = H - BarH - 96.0f;
	DrawRect(FLinearColor(1.0f, 0.42f, 0.12f, TextAlpha), PadX, TextY, 5.0f, 68.0f);

	FCanvasTextItem T1(FVector2D(PadX + 18.0f, TextY + 4.0f), FText::FromString(Title.ToUpper()), LargeFont ? LargeFont : MedFont, FLinearColor(1.0f, 1.0f, 1.0f, TextAlpha));
	T1.Scale = FVector2D(1.35f, 1.35f);
	Canvas->DrawItem(T1);

	FCanvasTextItem T2(FVector2D(PadX + 18.0f, TextY + 42.0f), FText::FromString(Sub), MedFont, FLinearColor(1.0f, 0.72f, 0.25f, TextAlpha));
	Canvas->DrawItem(T2);

	// Sağ alt köşede atlama ipucu + süre çubuğu
	const FString SkipStr = TEXT("[SPACE / ENTER] SINEMATIGI ATLA");
	float TW = 0.0f, TH = 0.0f;
	Canvas->StrLen(SmallFont, SkipStr, TW, TH);
	FCanvasTextItem SkipTxt(FVector2D(W - TW - 44.0f, H - BarH * 0.5f - TH * 0.5f), FText::FromString(SkipStr), SmallFont, FLinearColor(0.85f, 0.90f, 0.96f, 0.85f));
	Canvas->DrawItem(SkipTxt);
}
