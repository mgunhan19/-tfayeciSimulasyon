// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/EngineBaseTypes.h"
#include "Tickable.h"
#include "LoadingScreenSubsystem.generated.h"

class SFireLoadingScreen;
class UTexture2D;

/** Yükleme ekranında görünen içerik */
struct FLoadingScreenContent
{
	FString Title;
	FString Subtitle;
	FString Tip;
	/** /Game/FireSimulation/UI/Yukleme/ altındaki görselin adı */
	FString ImageName;
};

/**
 * Harita geçişlerinde siyah ekran yerine senaryonun görselini, adını ve bir ipucunu gösterir.
 * Sıra: ekran açılır, harita yüklenir, yeni harita akıcı çalışınca ekran yumuşakça kapanır.
 */
UCLASS()
class SIMULASYON_GAME_API ULoadingScreenSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	/** Yükleme ekranını açar, sonra haritaya geçer */
	static void Travel(const UObject* WorldContext, const FString& MapPath, const FLoadingScreenContent& Content, const FString& Options = FString());

	/** Yükleme ekranı oyunu örtüyor mu? Görev süresi bu sırada işlemez */
	static bool IsCovering(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return Phase != EPhase::Idle; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	/** Dünya boş verilirse Unreal nesneyi oyun içi saymaz ve hiç çalıştırmaz */
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual ETickableTickType GetTickableTickType() const override { return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(ULoadingScreenSubsystem, STATGROUP_Tickables); }

private:
	enum class EPhase : uint8 { Idle, Opening, Loading, Settling, Closing };

	void Begin(const FString& MapPath, const FLoadingScreenContent& Content, const FString& Options);
	void HandleMapLoaded(UWorld* LoadedWorld);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error);
	void RemoveScreen();

	EPhase Phase = EPhase::Idle;
	double PhaseStart = 0.0;
	double LastTick = 0.0;
	float Progress = 0.0f;
	int32 SmoothFrames = 0;
	FString PendingMap;
	FString PendingOptions;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Image = nullptr;

	TSharedPtr<SFireLoadingScreen> Screen;
};
