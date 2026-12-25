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

private:
	/** Ana menü arayüzü yüklenene kadar siyah perde; arayüz açılmazsa kendisi açar */
	void DrawMenuCurtain();
	void DrawIntroCinematicOverlay(AFireMissionManager* MissionManager);

	bool bMenuRequested = false;
	float MenuWaitSeconds = 0.0f;

	// Oyun içi ekran (FireSimulationHUD_InGame.cpp)
	void DrawGameplayHUD(AFireMissionManager* Manager, class AFireTruckVehicle* Truck);
	void DrawTaskCard(AFireMissionManager* Manager);
	/** Eğitim kartı: adım sayısı, yapılacak iş ve eğitmenin açıklaması */
	void DrawTrainingCard(AFireMissionManager* Manager, class AFirefighterCharacter* Firefighter);
	void DrawTopMessages(AFireMissionManager* Manager, class AFirefighterCharacter* Firefighter);
	void DrawObjectiveMarker(AFireMissionManager* Manager);
	void DrawWindIndicator();
	void DrawMissionEndScreen(AFireMissionManager* Manager, bool bVictory);
	void GoToMainMenu();
	FString GetNearbyInteractionText(AFireMissionManager* Manager, class AFirefighterCharacter* Firefighter) const;

	// Ortak çizim yardımcıları: hepsi Roboto ve ekran ölçeği kullanır
	float HudScale() const;
	bool EnsureHudFont();
	FVector2D HudMeasure(const FString& Str, float Size, bool bBold) const;
	void HudText(float X, float Y, const FString& Str, float Size, const FLinearColor& Color, bool bBold);
	float HudRichText(float X, float Y, const FString& Str, float Size, const FLinearColor& Color, bool bBold, bool bDraw);
	void HudWrap(const FString& Str, float Size, bool bBold, float MaxW, int32 MaxLines, TArray<FString>& OutLines);
	void HudPanel(float X, float Y, float W, float H, const FLinearColor& Accent);
	void HudBar(float X, float Y, float W, float H, float Ratio, const FLinearColor& Fill);
	void HudMessage(float& Y, const FString& Title, const FString& Body, const FString& Sub, const FLinearColor& Accent, float BodySize);
	void HudProgress(const FString& Title, const FString& Sub, float Ratio, const FLinearColor& Accent);

	void DrawDrivingOverlay(class AFireTruckVehicle* Truck);
	void DrawFirefighterVitals(class AFirefighterCharacter* Firefighter);
	void DrawSCBAVisorOverlay(class AFirefighterCharacter* Firefighter);
	void DrawThermalOverlay(class AFirefighterCharacter* Firefighter);
	void DrawAudioControls();
	void DrawCrosshair();
	void DrawHints();
	void DrawTacticalPanel(float X, float Y, float W, float H, const FLinearColor& HeaderColor, const FLinearColor& AccentColor, const FString& HeaderTitle = TEXT(""), float HeaderH = 26.0f);
	void EnsureUITexturesLoaded();
	void DrawUITexture(class UTexture2D* Tex, float X, float Y, float W, float H, const FLinearColor& Tint = FLinearColor::White);

	bool bUITexturesInitialized = false;
	UPROPERTY() TObjectPtr<class UTexture2D> TexSCBAVisor = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexVisorCondensation = nullptr;
	UPROPERTY() TObjectPtr<class UFont> HintFont = nullptr;
	UPROPERTY() TObjectPtr<class UTexture2D> TexStar = nullptr;

	/** Puan değişince görev kutusunun altında kısa süre görünen "+200" yazısı */
	void DrawScorePopup(AFireMissionManager* Manager);
	void HudStar(float X, float Y, float Size, bool bEarned);
	float TaskCardBottom = 0.0f;
	int32 LastShownScore = -1;
	int32 PopupAmount = 0;
	float PopupStart = -100.0f;
};

