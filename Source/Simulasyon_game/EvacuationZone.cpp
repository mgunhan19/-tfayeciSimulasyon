// Copyright Epic Games, Inc. All Rights Reserved.

#include "EvacuationZone.h"
#include "CivilianVictim.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "EmergencyMedKitActor.h"
#include "Engine/World.h"
#include "FireAudioHelper.h"
#include "FirefighterCharacter.h"
#include "Kismet/GameplayStatics.h"

AEvacuationZone::AEvacuationZone() {
  PrimaryActorTick.bCanEverTick = true;

  ZoneSphere = CreateDefaultSubobject<USphereComponent>(TEXT("ZoneSphere"));
  RootComponent = ZoneSphere;
  ZoneSphere->SetSphereRadius(250.0f);
  ZoneSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  ZoneSphere->SetCollisionResponseToAllChannels(ECR_Overlap);

  MarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MarkerMesh"));
  MarkerMesh->SetupAttachment(RootComponent);
  MarkerMesh->SetCollisionProfileName(TEXT("NoCollision"));

  BeaconLight =
      CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
  BeaconLight->SetupAttachment(RootComponent);
  BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
  BeaconLight->SetLightColor(FLinearColor(0.1f, 1.0f, 0.4f));
  BeaconLight->Intensity = 10000.0f;
  BeaconLight->AttenuationRadius = 800.0f;

  AmbulanceSirenAudio =
      CreateDefaultSubobject<UAudioComponent>(TEXT("AmbulanceSirenAudio"));
  AmbulanceSirenAudio->SetupAttachment(RootComponent);
  AmbulanceSirenAudio->bAutoActivate = false;
}

void AEvacuationZone::BeginPlay() {
  Super::BeginPlay();

  ZoneSphere->OnComponentBeginOverlap.AddDynamic(
      this, &AEvacuationZone::OnZoneBeginOverlap);

  if (MarkerMesh && MarkerMesh->GetStaticMesh() == nullptr) {
    UStaticMesh *CylinderMesh = LoadObject<UStaticMesh>(
        nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderMesh) {
      MarkerMesh->SetStaticMesh(CylinderMesh);
      MarkerMesh->SetRelativeScale3D(FVector(2.5f, 2.5f, 0.04f));
      MarkerMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
    }
  }

  if (AmbulanceSirenAudio && bEnableAmbulanceSiren) {
    UFireAudioHelper::ConfigureAudioComponent(AmbulanceSirenAudio,
                                              EFireAudioCategory::Vehicle);
    AmbulanceSirenAudio->SetSound(UFireAudioHelper::GetAmbulanceSirenSound());
    AmbulanceSirenAudio->SetVolumeMultiplier(
        0.28f * UFireAudioHelper::GetEffectiveVolume());
    AmbulanceSirenAudio->Play();
  }
}

void AEvacuationZone::Tick(float DeltaTime) {
  Super::Tick(DeltaTime);

  PulseTimer += DeltaTime * 3.0f;

  if (BeaconLight) {
    BeaconLight->SetIntensity(8000.0f + 4000.0f * FMath::Sin(PulseTimer));
  }

  if (GetWorld()) {
    DrawDebugCircle(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 15.0f),
                    ZoneSphere->GetScaledSphereRadius(), 32, FColor::Emerald,
                    false, 0.05f, 0, 3.5f, FVector(1, 0, 0), FVector(0, 1, 0));

    APawn *PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    const float DistToPlayer =
        PlayerPawn
            ? FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation())
            : 100000.0f;
    if (DistToPlayer < 400.0f) {
      DrawDebugString(GetWorld(),
                      GetActorLocation() + FVector(0.0f, 0.0f, 60.0f),
                      TEXT("🚑 Güvenli Ambulans Tahliye Noktası"), nullptr,
                      FColor::Emerald, 0.05f, false, 0.75f);
    }
  }
}

void AEvacuationZone::OnZoneBeginOverlap(
    UPrimitiveComponent *OverlappedComponent, AActor *OtherActor,
    UPrimitiveComponent *OtherComp, int32 OtherBodyIndex, bool bFromSweep,
    const FHitResult &SweepResult) {
  if (!OtherActor) {
    return;
  }

  // 1. İtfaiyeci kazazede veya ilk yardım çantası taşıyarak alana girdiyse
  if (AFirefighterCharacter *Firefighter =
          Cast<AFirefighterCharacter>(OtherActor)) {
    if (Firefighter->AssistedVictim &&
        !Firefighter->AssistedVictim->bIsRescued) {
      ACivilianVictim *SavedVictim = Firefighter->AssistedVictim;
      const FString Outcome = EvaluateHospitalOutcome(SavedVictim);
      SavedVictim->CompleteRescue(GetActorLocation());
      Firefighter->AssistedVictim = nullptr;

      if (GEngine) {
        GEngine->AddOnScreenDebugMessage(12, 8.0f, FColor::Cyan, Outcome);
      }
      OnEvacuationCompleted.Broadcast(SavedVictim);
    }

    if (Firefighter->CarriedMedKit &&
        Firefighter->CarriedMedKit->KitState == EMedKitState::Carried) {
      Firefighter->CarriedMedKit->CompleteDelivery(
          GetActorLocation() + FVector(60.0f, 60.0f, 15.0f));
      Firefighter->CarriedMedKit = nullptr;
    }
    return;
  }

  // 2. Kazazede doğrudan alana ulaştıysa
  if (ACivilianVictim *Victim = Cast<ACivilianVictim>(OtherActor)) {
    if (Victim->bIsBeingAssisted && !Victim->bIsRescued) {
      EvaluateHospitalOutcome(Victim);
      Victim->CompleteRescue(GetActorLocation());
      OnEvacuationCompleted.Broadcast(Victim);
    }
  }
}

FString AEvacuationZone::EvaluateHospitalOutcome(ACivilianVictim *Victim) {
  if (!Victim) {
    return TEXT("🏥 HASTANE SONUCU: Bilinmiyor");
  }

  FString Outcome;
  if (Victim->Health >= 70.0f) {
    Outcome = FString::Printf(TEXT("🏥 HASTANE SONUCU [Sağlık %%%.0f]: STABİL "
                                   "— Ayakta Oksijen Tedavisi ve Taburcu."),
                              Victim->Health);
  } else if (Victim->Health >= 35.0f) {
    Outcome =
        FString::Printf(TEXT("🏥 HASTANE SONUCU [Sağlık %%%.0f]: ORTA AĞIR — "
                             "Acil Servis & Duman Zehirlenmesi Gözetimi."),
                        Victim->Health);
  } else {
    Outcome = FString::Printf(TEXT("🏥 HASTANE SONUCU [Sağlık %%%.0f]: KRİTİK "
                                   "— Yoğun Bakım Acil Müdahale Sevk!"),
                              Victim->Health);
  }

  HospitalOutcomeReports.Add(Outcome);
  return Outcome;
}
