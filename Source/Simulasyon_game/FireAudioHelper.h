// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"
#include "FireAudioHelper.generated.h"

class UAudioComponent;

/**
 * 3D Ses Mesafe, Spatialization ve Occlusion Kategorileri
 */
UENUM(BlueprintType)
enum class EFireAudioCategory : uint8
{
	Fire      UMETA(DisplayName = "Yangın / Alev / Çıtırtı"),
	Vehicle   UMETA(DisplayName = "Araç / Siren / Motor"),
	Voice     UMETA(DisplayName = "Sivil Sesi / Öksürük / Çağrı"),
	Equipment UMETA(DisplayName = "Hortum / Tüp / Ekipman"),
	Impact    UMETA(DisplayName = "Darbe / Kırılma / Patlama")
};

/**
 * Yangın ve Kurtarma Simülasyonu Ses Yöneticisi
 * Gerçek WAV başlığı (48kHz) okuyucu, 3D spatialization, doğal duvar occlusion'ı,
 * katmanlı yangın sesleri ve ses seviyesi kontrolünü sağlar.
 */
UCLASS()
class SIMULASYON_GAME_API UFireAudioHelper : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	static float MasterVolume;
	static bool bIsMuted;

	// ----------------- GENEL SES KONTROLÜ -----------------
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static void SetMasterVolume(float NewVolume, UWorld* World = nullptr);

	UFUNCTION(BlueprintPure, Category = "FireSimulation|Audio")
	static float GetMasterVolume();

	UFUNCTION(BlueprintPure, Category = "FireSimulation|Audio")
	static float GetEffectiveVolume();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static void AdjustMasterVolume(float DeltaVolume, UWorld* World = nullptr);

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static void ToggleMute(UWorld* World = nullptr);

	UFUNCTION(BlueprintPure, Category = "FireSimulation|Audio")
	static bool IsMuted();

	static void ApplyMasterVolumeToEngine(UWorld* World);

	// ----------------- 3D ATTENUATION & OCCLUSION -----------------
	/** Belirtilen kategori için doğal 3D spatialization ve duvar/kapı occlusion ayarlarını döndürür */
	static FSoundAttenuationSettings BuildAttenuationSettings(EFireAudioCategory Category);

	/** AudioComponent'e 3D spatialization ve dengeli attenuation/occlusion uygular */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static void ConfigureAudioComponent(UAudioComponent* AudioComp, EFireAudioCategory Category);

	// ----------------- YANGIN SESLERİ (KATMANLI) -----------------
	/** Alçak frekanslı sıcak yangın uğultusu (Katman 1) */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFireRumbleSound();

	/** Parlak ve net ahşap/alev çıtırtısı (Katman 2) */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFireCrackleSound();

	/** Rastgele alev patlaması / kor çıtlaması (Katman 3 - Tek seferlik) */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFirePopSound();

	/** Alev üflemesi / Backdraft parlaması */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFireWhooshSound();

	/** Tam spektrumlu birleşik yangın döngüsü (geriye dönük uyumluluk) */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFireLoopSound();

	/** Ateşe su/köpük temas ettiğinde çıkan buhar cızırtısı */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFireSizzleSound();

	/** Yangının tamamen söndüğü an çıkan buhar/sönme sesi */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFireExtinguishedSound();

	// ----------------- SÖNDÜRME & EKİPMAN SESLERİ -----------------
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetExtinguisherSpraySound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetHoseWaterSpraySound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFoamSpraySound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetDryChemSpraySound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetRadioStaticSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetSCBABreathSound();

	/** NFPA itfaiyeci PASS tehlike alarmı (düşük oksijen / hareketsizlik) */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetPASSAlarmSound();

	/** Yüksek nabızda itfaiyeci kalp atışı sesi */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetHeartbeatSound();

	// ----------------- ARAÇ & ALARM SESLERİ -----------------
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetAmbulanceSirenSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetStationAlarmSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFireTruckSirenSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetFireTruckEngineSound();

	// ----------------- SİVİL & ÇEVRESEL OLAY SESLERİ -----------------
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetCivilianCoughSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetCivilianHelpSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetDoorBreachSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetGlassBreakSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetStructureCreakSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetGasExplosionSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetElectricArcSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetHerdingHornSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetAnimalPanicSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetPoleSlideSound();

	/** Ekipman giyme: kumaş hışırtısı, fermuar, toka */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetGearClothSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetGearZipSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWave* GetGearBuckleSound();
	/** Alüminyum merdiven basamağına basan çizme */
	static USoundWave* GetLadderStepSound();

private:
	/** WAV dosyasının gerçek fmt/data chunk'larını (örnekleme hızı ve kanal sayısı dahil) okuyarak ses üretir */
	static USoundWave* CreateSoundFromWav(const FString& RelativeWavPath, int32 LoopCount = 1, EFireAudioCategory Category = EFireAudioCategory::Equipment);

public:
	// Hayvan, kedi, helikopter ve ortam sesleri
	static USoundWave* GetAnimalCallSound(int32 SpeciesIndex);
	static USoundWave* GetCatMeowSound();
	static USoundWave* GetHelicopterSound();
	static USoundWave* GetAmbienceSound(const FString& FileName);
	static USoundAttenuation* GetSharedAttenuation(EFireAudioCategory Category);

private:
	static USoundWave* BuildWave(TSharedPtr<TArray<uint8>, ESPMode::ThreadSafe> Pcm, int32 SampleRate, int32 NumChannels, int32 Frames, int32 LoopCount, EFireAudioCategory Category);
};
