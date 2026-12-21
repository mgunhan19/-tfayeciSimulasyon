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
	static USoundWaveProcedural* GetFireRumbleSound();

	/** Parlak ve net ahşap/alev çıtırtısı (Katman 2) */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetFireCrackleSound();

	/** Rastgele alev patlaması / kor çıtlaması (Katman 3 - Tek seferlik) */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetFirePopSound();

	/** Alev üflemesi / Backdraft parlaması */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetFireWhooshSound();

	/** Tam spektrumlu birleşik yangın döngüsü (geriye dönük uyumluluk) */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetFireLoopSound();

	/** Ateşe su/köpük temas ettiğinde çıkan buhar cızırtısı */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetFireSizzleSound();

	/** Yangının tamamen söndüğü an çıkan buhar/sönme sesi */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetFireExtinguishedSound();

	// ----------------- SÖNDÜRME & EKİPMAN SESLERİ -----------------
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetExtinguisherSpraySound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetHoseWaterSpraySound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetFoamSpraySound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetDryChemSpraySound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetRadioStaticSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetSCBABreathSound();

	/** NFPA itfaiyeci PASS tehlike alarmı (düşük oksijen / hareketsizlik) */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetPASSAlarmSound();

	/** Yüksek nabızda itfaiyeci kalp atışı sesi */
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetHeartbeatSound();

	// ----------------- ARAÇ & ALARM SESLERİ -----------------
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetAmbulanceSirenSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetStationAlarmSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetFireTruckSirenSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetFireTruckEngineSound();

	// ----------------- SİVİL & ÇEVRESEL OLAY SESLERİ -----------------
	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetCivilianCoughSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetCivilianHelpSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetDoorBreachSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetGlassBreakSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetStructureCreakSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetGasExplosionSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetElectricArcSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetHerdingHornSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetAnimalPanicSound();

	UFUNCTION(BlueprintCallable, Category = "FireSimulation|Audio")
	static USoundWaveProcedural* GetPoleSlideSound();

private:
	/** WAV dosyasının gerçek fmt/data chunk'larını (örnekleme hızı ve kanal sayısı dahil) okuyarak ses üretir */
	static USoundWaveProcedural* CreateSoundFromWav(const FString& RelativeWavPath, int32 LoopCount = 1);
};
