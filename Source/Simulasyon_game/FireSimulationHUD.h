// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FireMissionManager.h"
#include "FireSimulationHUD.generated.h"

class AFireMissionManager;

/**
 * Yangın ve Kurtarma Simülasyonu Özel HUD Sınıfı
 * Ekranın tam ortasında profesyonel zafer paneli, canlı görev göstergeleri ve ses kontrol panelini çizer.
 */
UCLASS()
class SIMULASYON_GAME_API AFireSimulationHUD : public AHUD
{
	GENERATED_BODY()

public:
	AFireSimulationHUD();

	virtual void DrawHUD() override;

	/** Sol taraftaki görev listesi açık mı yoksa kompakt modda mı? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bIsMissionPanelExpanded = false;

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void ToggleMissionPanel() { bIsMissionPanelExpanded = !bIsMissionPanelExpanded; }

	/** Vitrin videosu kaydı için menü sekmesini ve seçili senaryoyu programatik ayarlar */
	void SetShowcaseMenuState(int32 TabIndex, int32 ScenarioIndex)
	{
		ActiveMenuTab = static_cast<EMainMenuTab>(FMath::Clamp(TabIndex, 0, 2));
		MenuSelectedIndex = FMath::Max(0, ScenarioIndex);
	}

private:
	enum class EMainMenuTab : uint8
	{
		Home,
		ScenarioSelect,
		Settings
	};

	void DrawScenarioSelectionMenu(AFireMissionManager* MissionManager);
	void DrawIntroCinematicOverlay(AFireMissionManager* MissionManager);
	void DrawCenteredVictoryScreen(AFireMissionManager* MissionManager);

	EMainMenuTab ActiveMenuTab = EMainMenuTab::Home;
	int32 MenuSelectedIndex = 0;
	EMissionDifficulty MenuSelectedDifficulty = EMissionDifficulty::Normal;
	float MenuFadeAlpha = 0.0f;
	bool bLaunchingScenario = false;
	float LaunchFadeTimer = 0.0f;
	FString LoadingTipText;
	UPROPERTY()
	TObjectPtr<class UScenarioDataAsset> PendingLaunchScenario = nullptr;
	void DrawCenteredDefeatScreen(AFireMissionManager* MissionManager);
	void DrawInGameOverlay(AFireMissionManager* MissionManager);
	void DrawPriorityAndGuidanceOverlay(AFireMissionManager* MissionManager);
	void DrawDrivingOverlay(class AFireTruckVehicle* Truck);
	void DrawFirefighterVitals(class AFirefighterCharacter* Firefighter);
	void DrawSCBAVisorOverlay(class AFirefighterCharacter* Firefighter);
	void DrawThermalOverlay(class AFirefighterCharacter* Firefighter);
	void DrawAudioControls();
	void DrawCrosshair();
	void DrawTacticalPanel(float X, float Y, float W, float H, const FLinearColor& HeaderColor, const FLinearColor& AccentColor, const FString& HeaderTitle = TEXT(""), float HeaderH = 26.0f);
	void EnsureUITexturesLoaded();
	void DrawUITexture(class UTexture2D* Tex, float X, float Y, float W, float H, const FLinearColor& Tint = FLinearColor::White);

	bool bUITexturesInitialized = false;
	UPROPERTY() TObjectPtr<class UTexture2D> TexKioskFrame = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexAlertBanner = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexBtnNavy = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexBtnFire = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexBtnGreen = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexBtnRed = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexSurvivalCard = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexMedicalCard = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexSCBAVisor = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexVisorCondensation = nullptr;
};

