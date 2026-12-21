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
		Settings.AttenuationShapeExtents = FVector(120.0f, 0.0f, 0.0f);
		Settings.FalloffDistance = 2200.0f;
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

USoundWaveProcedural* UFireAudioHelper::CreateSoundFromWav(const FString& RelativeWavPath, int32 LoopCount)
{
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

	USoundWaveProcedural* Sound = NewObject<USoundWaveProcedural>();
	if (!Sound)
	{
		return nullptr;
	}

	Sound->SetSampleRate(SampleRate);
	Sound->NumChannels = NumChannels;
	Sound->Duration = (static_cast<float>(FramesPerLoop) * static_cast<float>(LoopCount)) / static_cast<float>(SampleRate);
	Sound->TotalSamples = FramesPerLoop * LoopCount;
	Sound->bLooping = false;

	const uint8* PcmStart = FileData.GetData() + DataOffset;
	for (int32 c = 0; c < LoopCount; ++c)
	{
		Sound->QueueAudio(PcmStart, DataSize);
	}

	return Sound;
}

// ----------------- YANGIN SESLERİ -----------------
USoundWaveProcedural* UFireAudioHelper::GetFireRumbleSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Rumble.wav"), 40); // ~240 sn kesintisiz
}

USoundWaveProcedural* UFireAudioHelper::GetFireCrackleSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Crackle.wav"), 40); // ~240 sn kesintisiz
}

USoundWaveProcedural* UFireAudioHelper::GetFirePopSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Pop.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetFireWhooshSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Whoosh.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetFireLoopSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Loop.wav"), 40);
}

USoundWaveProcedural* UFireAudioHelper::GetFireSizzleSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Sizzle.wav"), 4);
}

USoundWaveProcedural* UFireAudioHelper::GetFireExtinguishedSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Fire_Extinguished.wav"), 1);
}

// ----------------- SÖNDÜRME & EKİPMAN -----------------
USoundWaveProcedural* UFireAudioHelper::GetExtinguisherSpraySound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Extinguisher_Spray.wav"), 30);
}

USoundWaveProcedural* UFireAudioHelper::GetHoseWaterSpraySound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Hose_Water_Spray.wav"), 30);
}

USoundWaveProcedural* UFireAudioHelper::GetFoamSpraySound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Foam_Spray.wav"), 30);
}

USoundWaveProcedural* UFireAudioHelper::GetDryChemSpraySound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/DryChem_Spray.wav"), 30);
}

USoundWaveProcedural* UFireAudioHelper::GetRadioStaticSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Radio_Static.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetSCBABreathSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/SCBA_Breath.wav"), 40);
}

USoundWaveProcedural* UFireAudioHelper::GetPASSAlarmSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/PASS_Alarm.wav"), 30);
}

USoundWaveProcedural* UFireAudioHelper::GetHeartbeatSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Heartbeat_Pulse.wav"), 40);
}

// ----------------- ARAÇ & ALARM -----------------
USoundWaveProcedural* UFireAudioHelper::GetAmbulanceSirenSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Ambulance_Siren.wav"), 40);
}

USoundWaveProcedural* UFireAudioHelper::GetStationAlarmSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Station_Alarm.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetFireTruckSirenSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Truck_Siren.wav"), 40);
}

USoundWaveProcedural* UFireAudioHelper::GetFireTruckEngineSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Truck_Engine.wav"), 40);
}

// ----------------- SİVİL & ÇEVRESEL OLAYLAR -----------------
USoundWaveProcedural* UFireAudioHelper::GetCivilianCoughSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Civilian_Cough.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetCivilianHelpSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Civilian_Help.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetDoorBreachSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Door_Breach.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetGlassBreakSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Glass_Break.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetStructureCreakSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Structure_Creak.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetGasExplosionSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Gas_Explosion.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetElectricArcSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Electric_Arc.wav"), 20);
}

USoundWaveProcedural* UFireAudioHelper::GetHerdingHornSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Herding_Horn.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetAnimalPanicSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Animal_Panic.wav"), 1);
}

USoundWaveProcedural* UFireAudioHelper::GetPoleSlideSound()
{
	return CreateSoundFromWav(TEXT("FireSimulation/Audio/Pole_Slide.wav"), 1);
}
