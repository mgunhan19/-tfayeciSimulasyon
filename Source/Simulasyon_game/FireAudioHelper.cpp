// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireAudioHelper.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/Engine.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"

float UFireAudioHelper::MasterVolume = 0.85f;
bool UFireAudioHelper::bIsMuted = false;

void UFireAudioHelper::SetMasterVolume(float NewVolume, UWorld* World)
{
	MasterVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	ApplyMasterVolumeToEngine(World);
}

float UFireAudioHelper::GetMasterVolume()
{
	return MasterVolume;
}

float UFireAudioHelper::GetEffectiveVolume()
{
	return bIsMuted ? 0.0f : MasterVolume;
}

void UFireAudioHelper::AdjustMasterVolume(float DeltaVolume, UWorld* World)
{
	if (bIsMuted && DeltaVolume > 0.0f)
	{
		bIsMuted = false;
	}
	SetMasterVolume(MasterVolume + DeltaVolume, World);
}

void UFireAudioHelper::ToggleMute(UWorld* World)
{
	bIsMuted = !bIsMuted;
	ApplyMasterVolumeToEngine(World);
}

bool UFireAudioHelper::IsMuted()
{
	return bIsMuted;
}

void UFireAudioHelper::ApplyMasterVolumeToEngine(UWorld* World)
{
	// Sadece ana ses cihazının geçici master seviyesini ayarla.
	// Tek tek AudioComponent'lerin VolumeMultiplier değerlerini ezme (3D mesafe ve katman dengesi korunsun).
	if (GEngine)
	{
		if (FAudioDevice* AudioDev = GEngine->GetMainAudioDeviceRaw())
		{
			AudioDev->SetTransientPrimaryVolume(GetEffectiveVolume());
		}
	}
}

FSoundAttenuationSettings UFireAudioHelper::BuildAttenuationSettings(EFireAudioCategory Category)
{
	FSoundAttenuationSettings Settings;
	Settings.bAttenuate = true;
	Settings.bSpatialize = true;
	Settings.SpatializationAlgorithm = ESoundSpatializationAlgorithm::SPATIALIZATION_Default;
	Settings.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	Settings.AttenuationShape = EAttenuationShape::Sphere;

	// Aşırı boğukluğu önlemek için agresif hava emilimini (LPF) hafif ve yüksek frekansta tut
	Settings.bAttenuateWithLPF = true;
	Settings.LPFRadiusMin = 1200.0f;
	Settings.LPFRadiusMax = 3800.0f;
	Settings.LPFFrequencyAtMin = 20000.0f;
	Settings.LPFFrequencyAtMax = 6500.0f;

	// Varsayılan doğal duvar/kapı occlusion'ı (yalnızca gerçekten engel varken yumuşak kısma)
	Settings.bEnableOcclusion = true;
	Settings.OcclusionTraceChannel = ECC_Visibility;
	Settings.OcclusionLowPassFilterFrequency = 1900.0f;
	Settings.OcclusionVolumeAttenuation = 0.55f;
	Settings.OcclusionInterpolationTime = 0.22f;

	// İç mekân reverb gönderimi etkin
	Settings.bEnableReverbSend = true;
	Settings.ReverbSendMethod = EReverbSendMethod::Linear;
	Settings.ReverbWetLevelMin = 0.12f;
	Settings.ReverbWetLevelMax = 0.42f;
	Settings.ReverbDistanceMin = 150.0f;
	Settings.ReverbDistanceMax = 1800.0f;

	switch (Category)
	{
	case EFireAudioCategory::Fire:
		// Olay yerinde net duyulur, 20 metreden sonra hiç duyulmaz
		Settings.DistanceAlgorithm = EAttenuationDistanceModel::Linear;
		Settings.AttenuationShapeExtents = FVector(250.0f, 0.0f, 0.0f);
		Settings.FalloffDistance = 1750.0f;
		Settings.OcclusionLowPassFilterFrequency = 1750.0f;
		Settings.OcclusionVolumeAttenuation = 0.50f;
		break;

	case EFireAudioCategory::Vehicle:
		Settings.AttenuationShapeExtents = FVector(320.0f, 0.0f, 0.0f);
		Settings.FalloffDistance = 6800.0f;
		Settings.LPFRadiusMin = 2200.0f;
		Settings.LPFRadiusMax = 6800.0f;
		Settings.LPFFrequencyAtMax = 5500.0f;
		Settings.OcclusionLowPassFilterFrequency = 2200.0f;
		Settings.OcclusionVolumeAttenuation = 0.60f;
		break;

	case EFireAudioCategory::Voice:
		Settings.AttenuationShapeExtents = FVector(90.0f, 0.0f, 0.0f);
		Settings.FalloffDistance = 1900.0f;
		Settings.OcclusionLowPassFilterFrequency = 2100.0f;
		Settings.OcclusionVolumeAttenuation = 0.62f;
		break;

	case EFireAudioCategory::Equipment:
		Settings.AttenuationShapeExtents = FVector(100.0f, 0.0f, 0.0f);
		Settings.FalloffDistance = 1500.0f;
		Settings.bEnableOcclusion = false; // Oyuncunun kendi ekipmanı boğulmasın
		Settings.bAttenuateWithLPF = false;
		break;

	case EFireAudioCategory::Impact:
		Settings.AttenuationShapeExtents = FVector(220.0f, 0.0f, 0.0f);
		Settings.FalloffDistance = 4200.0f;
		Settings.OcclusionLowPassFilterFrequency = 2400.0f;
		Settings.OcclusionVolumeAttenuation = 0.68f;
		break;
	}

	return Settings;
}

void UFireAudioHelper::ConfigureAudioComponent(UAudioComponent* AudioComp, EFireAudioCategory Category)
{
	if (!AudioComp)
	{
		return;
	}

	AudioComp->bAllowSpatialization = true;
	AudioComp->bOverrideAttenuation = true;
	AudioComp->AttenuationOverrides = BuildAttenuationSettings(Category);
}

USoundAttenuation* UFireAudioHelper::GetSharedAttenuation(EFireAudioCategory Category)
{
	static TMap<EFireAudioCategory, USoundAttenuation*> Cache;
	USoundAttenuation*& Entry = Cache.FindOrAdd(Category);
	if (!Entry)
	{
		Entry = NewObject<USoundAttenuation>(GetTransientPackage());
		Entry->AddToRoot();
		Entry->Attenuation = BuildAttenuationSettings(Category);
	}
	return Entry;
}

USoundWave* UFireAudioHelper::CreateSoundFromWav(const FString& RelativeWavPath, int32 LoopCount, EFireAudioCategory Category)
{
	// Asıl kaynak içe aktarılmış ses varlığıdır: kısa sesler bitince kendiliğinden kapanır, sürekli sesler motor tarafından döndürülür
	static TMap<FString, USoundWave*> AssetCache;
	USoundWave* Asset = nullptr;
	if (USoundWave** Found = AssetCache.Find(RelativeWavPath))
	{
		Asset = *Found;
	}
	else
	{
		const FString Name = FPaths::GetBaseFilename(RelativeWavPath);
		Asset = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/%s/%s.%s"), *FPaths::GetPath(RelativeWavPath), *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Asset)
		{
			Asset->AddToRoot();
			Asset->bLooping = LoopCount >= 30;
			Asset->VirtualizationMode = Asset->bLooping ? EVirtualizationMode::PlayWhenSilent : EVirtualizationMode::Disabled;
			Asset->AttenuationSettings = GetSharedAttenuation(Category);
		}
		AssetCache.Add(RelativeWavPath, Asset);
	}
	if (Asset)
	{
		return Asset;
	}

	// Her dosya diskten bir kez okunur; sürekli sesler bellekte kopyalanmadan aynı veriyi döndürür
	struct FCachedWav
	{
		TSharedPtr<TArray<uint8>, ESPMode::ThreadSafe> Pcm;
		int32 SampleRate = 48000;
		int32 NumChannels = 1;
		int32 Frames = 0;
	};
	static TMap<FString, FCachedWav> WavCache;
	if (const FCachedWav* Cached = WavCache.Find(RelativeWavPath))
	{
		return BuildWave(Cached->Pcm, Cached->SampleRate, Cached->NumChannels, Cached->Frames, LoopCount, Category);
	}

	const FString FullPath = FPaths::ProjectContentDir() / RelativeWavPath;
	TArray<uint8> FileData;

	if (!FFileHelper::LoadFileToArray(FileData, *FullPath) || FileData.Num() < 44)
	{
		return nullptr;
	}

	// 1. WAV Header doğrulaması (RIFF / WAVE)
	if (FileData[0] != 'R' || FileData[1] != 'I' || FileData[2] != 'F' || FileData[3] != 'F')
	{
		return nullptr;
	}

	// 2. fmt ve data chunk'larını doğru biçimde oku (gerçek örnekleme hızı ve kanal sayısı)
	int32 SampleRate = 48000;
	int32 NumChannels = 1;
	int32 BitsPerSample = 16;
	int32 DataOffset = -1;
	int32 DataSize = 0;

	int32 Cursor = 12;
	while (Cursor + 8 <= FileData.Num())
	{
		const uint8* ChunkId = FileData.GetData() + Cursor;
		uint32 ChunkSize = 0;
		FMemory::Memcpy(&ChunkSize, FileData.GetData() + Cursor + 4, sizeof(uint32));

		if (ChunkId[0] == 'f' && ChunkId[1] == 'm' && ChunkId[2] == 't' && ChunkId[3] == ' ')
		{
			if (Cursor + 24 <= FileData.Num())
			{
				uint16 Channels = 1;
				uint32 Rate = 48000;
				uint16 Bits = 16;
				FMemory::Memcpy(&Channels, FileData.GetData() + Cursor + 10, sizeof(uint16));
				FMemory::Memcpy(&Rate, FileData.GetData() + Cursor + 12, sizeof(uint32));
				FMemory::Memcpy(&Bits, FileData.GetData() + Cursor + 22, sizeof(uint16));
				NumChannels = FMath::Max<int32>(1, Channels);
				SampleRate = FMath::Max<int32>(8000, Rate);
				BitsPerSample = FMath::Max<int32>(8, Bits);
			}
		}
		else if (ChunkId[0] == 'd' && ChunkId[1] == 'a' && ChunkId[2] == 't' && ChunkId[3] == 'a')
		{
			DataOffset = Cursor + 8;
			DataSize = FMath::Min<int32>(static_cast<int32>(ChunkSize), FileData.Num() - DataOffset);
			break;
		}

		// Chunk boyutunu çift bayta hizala
		Cursor += 8 + static_cast<int32>(ChunkSize) + (ChunkSize & 1);
	}

	if (DataOffset < 0 || DataSize <= 0)
	{
		return nullptr;
	}

	const int32 BytesPerSample = FMath::Max(1, BitsPerSample / 8);
	const int32 FrameSize = BytesPerSample * NumChannels;
	const int32 FramesPerLoop = DataSize / FMath::Max(1, FrameSize);

	FCachedWav& NewEntry = WavCache.Add(RelativeWavPath);
	NewEntry.Pcm = MakeShared<TArray<uint8>, ESPMode::ThreadSafe>(FileData.GetData() + DataOffset, FramesPerLoop * FrameSize);
	NewEntry.SampleRate = SampleRate;
	NewEntry.NumChannels = NumChannels;
	NewEntry.Frames = FramesPerLoop;
	return BuildWave(NewEntry.Pcm, SampleRate, NumChannels, FramesPerLoop, LoopCount, Category);
}

USoundWave* UFireAudioHelper::BuildWave(TSharedPtr<TArray<uint8>, ESPMode::ThreadSafe> Pcm, int32 SampleRate, int32 NumChannels, int32 Frames, int32 LoopCount, EFireAudioCategory Category)
{
	USoundWaveProcedural* Sound = NewObject<USoundWaveProcedural>();
	if (!Sound || !Pcm.IsValid() || Pcm->Num() == 0)
	{
		return nullptr;
	}

	Sound->SetSampleRate(SampleRate);
	Sound->NumChannels = NumChannels;
	Sound->bLooping = false;
	// Yerinde çalınan her ses uzaklaştıkça kısılır (2B çalınanları etkilemez)
	Sound->AttenuationSettings = GetSharedAttenuation(Category);

	if (LoopCount >= 30)
	{
		// Sürekli ses: kuyruk azaldıkça aynı veri yeniden eklenir
		Sound->Duration = INDEFINITELY_LOOPING_DURATION;
		Sound->OnSoundWaveProceduralUnderflow.BindLambda([Pcm](USoundWaveProcedural* Wave, int32 SamplesNeeded)
		{
			if (Wave)
			{
				Wave->QueueAudio(Pcm->GetData(), Pcm->Num());
			}
		});
		Sound->QueueAudio(Pcm->GetData(), Pcm->Num());
	}
	else
	{
		Sound->Duration = (static_cast<float>(Frames) * static_cast<float>(LoopCount)) / static_cast<float>(SampleRate);
		Sound->TotalSamples = Frames * LoopCount;
		for (int32 c = 0; c < LoopCount; ++c)
		{
			Sound->QueueAudio(Pcm->GetData(), Pcm->Num());
		}
	}
	return Sound;
}

// ----------------- YANGIN SESLERİ -----------------
USoundWave* UFireAudioHelper::GetFireRumbleSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Rumble.wav"), 40, EFireAudioCategory::Fire); // ~240 sn kesintisiz
}

USoundWave* UFireAudioHelper::GetFireCrackleSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Crackle.wav"), 40, EFireAudioCategory::Fire); // ~240 sn kesintisiz
}

USoundWave* UFireAudioHelper::GetFirePopSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Pop.wav"), 1, EFireAudioCategory::Fire);
}

USoundWave* UFireAudioHelper::GetFireWhooshSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Whoosh.wav"), 1, EFireAudioCategory::Fire);
}

USoundWave* UFireAudioHelper::GetFireLoopSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Loop.wav"), 40, EFireAudioCategory::Fire);
}

USoundWave* UFireAudioHelper::GetFireSizzleSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Sizzle.wav"), 4, EFireAudioCategory::Fire);
}

USoundWave* UFireAudioHelper::GetFireExtinguishedSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Extinguished.wav"), 1, EFireAudioCategory::Fire);
}

// ----------------- SÖNDÜRME & EKİPMAN -----------------
USoundWave* UFireAudioHelper::GetExtinguisherSpraySound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Extinguisher_Spray.wav"), 30);
}

USoundWave* UFireAudioHelper::GetHoseWaterSpraySound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Hose_Water_Spray.wav"), 30);
}

USoundWave* UFireAudioHelper::GetFoamSpraySound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Foam_Spray.wav"), 30);
}

USoundWave* UFireAudioHelper::GetDryChemSpraySound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/DryChem_Spray.wav"), 30);
}

USoundWave* UFireAudioHelper::GetRadioStaticSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Radio_Static.wav"), 1);
}

USoundWave* UFireAudioHelper::GetSCBABreathSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/SCBA_Breath.wav"), 40);
}

USoundWave* UFireAudioHelper::GetPASSAlarmSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/PASS_Alarm.wav"), 30);
}

USoundWave* UFireAudioHelper::GetHeartbeatSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Heartbeat_Pulse.wav"), 40);
}

// ----------------- ARAÇ & ALARM -----------------
USoundWave* UFireAudioHelper::GetAmbulanceSirenSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Ambulance_Siren.wav"), 40, EFireAudioCategory::Vehicle);
}

USoundWave* UFireAudioHelper::GetStationAlarmSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Station_Alarm.wav"), 1);
}

USoundWave* UFireAudioHelper::GetFireTruckSirenSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Truck_Siren.wav"), 40, EFireAudioCategory::Vehicle);
}

USoundWave* UFireAudioHelper::GetFireTruckEngineSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Truck_Engine.wav"), 40, EFireAudioCategory::Vehicle);
}

// ----------------- SİVİL & ÇEVRESEL OLAYLAR -----------------
USoundWave* UFireAudioHelper::GetCivilianCoughSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Civilian_Cough.wav"), 1, EFireAudioCategory::Voice);
}

USoundWave* UFireAudioHelper::GetCivilianHelpSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Civilian_Help.wav"), 1, EFireAudioCategory::Voice);
}

USoundWave* UFireAudioHelper::GetDoorBreachSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Door_Breach.wav"), 1, EFireAudioCategory::Impact);
}

USoundWave* UFireAudioHelper::GetGlassBreakSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Glass_Break.wav"), 1, EFireAudioCategory::Impact);
}

USoundWave* UFireAudioHelper::GetStructureCreakSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Structure_Creak.wav"), 1, EFireAudioCategory::Impact);
}

USoundWave* UFireAudioHelper::GetGasExplosionSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Gas_Explosion.wav"), 1, EFireAudioCategory::Impact);
}

USoundWave* UFireAudioHelper::GetElectricArcSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Electric_Arc.wav"), 20, EFireAudioCategory::Impact);
}

USoundWave* UFireAudioHelper::GetHerdingHornSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Herding_Horn.wav"), 1, EFireAudioCategory::Impact);
}

USoundWave* UFireAudioHelper::GetAnimalPanicSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Animal_Panic.wav"), 1, EFireAudioCategory::Voice);
}

USoundWave* UFireAudioHelper::GetAnimalCallSound(int32 SpeciesIndex)
{
	// Sıra EForestAnimalSpecies ile aynıdır: geyik, tilki, yavru geyik, kuş
	const TCHAR* Path = (SpeciesIndex == 1) ? TEXT("FireSimulation/Audio/Animal_Fox.wav")
		: ((SpeciesIndex == 3) ? TEXT("FireSimulation/Audio/Animal_Bird.wav") : TEXT("FireSimulation/Audio/Animal_Deer.wav"));
	return CreateSoundFromWav(Path, 1, EFireAudioCategory::Voice);
}

USoundWave* UFireAudioHelper::GetCatMeowSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Cat_Meow.wav"), 1, EFireAudioCategory::Voice);
}

USoundWave* UFireAudioHelper::GetHelicopterSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Helikopter.wav"), 40, EFireAudioCategory::Vehicle);
}

USoundWave* UFireAudioHelper::GetAmbienceSound(const FString& FileName)
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/") + FileName, 40, EFireAudioCategory::Equipment);
}

USoundWave* UFireAudioHelper::GetPoleSlideSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Pole_Slide.wav"), 1);
}

USoundWave* UFireAudioHelper::GetGearClothSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Gear_Cloth.wav"), 1);
}

USoundWave* UFireAudioHelper::GetGearZipSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Gear_Zip.wav"), 1);
}

USoundWave* UFireAudioHelper::GetLadderStepSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Ladder_Step.wav"), 1);
}

USoundWave* UFireAudioHelper::GetGearBuckleSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Gear_Buckle.wav"), 1);
}
