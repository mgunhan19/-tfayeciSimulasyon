// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ScenarioIntroDirector.generated.h"

class UCameraComponent;
class UAudioComponent;
class ULevelSequencePlayer;
class ALevelSequenceActor;
class UScenarioDataAsset;
class AFireMissionManager;

/**
 * Her senaryo başlangıcında ~10 saniyelik giriş sinematiğini yöneten aktör.
 * - Varsa Level Sequence (ULevelSequencePlayer) oynatır; yoksa 3 noktalı dolly/crane kamera rayı kullanır.
 * - İtfaiye aracını hafifçe ilerletir, telsiz/siren sesi çalar, kamera sallantısı ekler.
 * - Space/Enter ile atlanabilir; biter bitmez kontrolü oyuncuya devredip HUD ve sayacı başlatır.
 */
UCLASS()
class SIMULASYON_GAME_API AScenarioIntroDirector : public AActor
{
	GENERATED_BODY()

public:
	AScenarioIntroDirector();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	TObjectPtr<UCameraComponent> IntroCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	TObjectPtr<UAudioComponent> RadioAudio;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	TObjectPtr<UAudioComponent> SirenAudio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic", meta = (ClampMin = "3.0", ClampMax = "25.0"))
	float DurationSeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic", meta = (ClampMin = "0.0", ClampMax = "15.0"))
	float HandheldShakeAmplitude = 2.8f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	float ElapsedTime = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	bool bIsPlaying = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	FString DisplayTitle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	FString DisplaySubtitle;

	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void StartIntro(UScenarioDataAsset* ScenarioData, AFireMissionManager* MissionManager);

	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void SkipOrFinishIntro();

	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY()
	TObjectPtr<UScenarioDataAsset> CachedScenario = nullptr;

	UPROPERTY()
	TObjectPtr<AFireMissionManager> CachedManager = nullptr;

	UPROPERTY()
	TObjectPtr<ULevelSequencePlayer> SequencePlayer = nullptr;

	UPROPERTY()
	TObjectPtr<ALevelSequenceActor> SequenceActor = nullptr;

	bool bUsingLevelSequence = false;
	bool bRadioPlayed = false;

	FVector EvaluateCameraRail(float Alpha) const;
};
