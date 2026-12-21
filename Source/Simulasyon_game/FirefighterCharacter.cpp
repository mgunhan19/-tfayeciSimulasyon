// Copyright Epic Games, Inc. All Rights Reserved.

#include "FirefighterCharacter.h"
#include "FireExtinguisher.h"
#include "FireClassificationDataAsset.h"
#include "FireActor.h"
#include "StructuralDebrisActor.h"
#include "BreachDoorActor.h"
#include "FireGearLockerActor.h"
#include "CivilianVictim.h"
#include "FireMissionManager.h"
#include "ElectricPanelActor.h"
#include "GasValveActor.h"
#include "EmergencyMedKitActor.h"
#include "FireAudioHelper.h"
#include "FireTruckVehicle.h"
#include "FireStationPole.h"
#include "EvacuationZone.h"
#include "Scenarios/ForestAnimalActor.h"
#include "FireSimulationHUD.h"
#include "DrawDebugHelpers.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PostProcessVolume.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/SkyLight.h"
#include "Animation/AnimInstance.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

AFirefighterCharacter::AFirefighterCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// Karakter kapsülü duvarların içinden asla geçemez (Katı WorldStatic çarpışması ve CCD):
	if (GetCapsuleComponent())
	{
		GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
		GetCapsuleComponent()->BodyInstance.bUseCCD = true;
	}

	// Kamera ayarları: Rahat iç mekan omuz üstü açısı (Asla tavanın içine girmez veya duvarların dışına fırlamaz)
	if (USpringArmComponent* Boom = GetCameraBoom())
	{
		Boom->TargetArmLength = 260.0f;
		Boom->SocketOffset = FVector(0.0f, 45.0f, 45.0f);
		Boom->bDoCollisionTest = true;
		Boom->ProbeSize = 12.0f;
		Boom->CameraLagSpeed = 12.0f;
		Boom->bEnableCameraLag = true;
	}

	// Karakter Mesh ve Animasyon Blueprint'i kurucu fonksiyon seviyesinde kesin bağla
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	if (MeshFinder.Succeeded() && GetMesh())
	{
		GetMesh()->SetSkeletalMeshAsset(MeshFinder.Object);
		GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
		GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> AnimBPFinder(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
	if (AnimBPFinder.Succeeded() && GetMesh())
	{
		GetMesh()->SetAnimInstanceClass(AnimBPFinder.Class);
	}

	// İtfaiyeci feneri (Gözü yormayan dengeli Candelas aydınlatma — varsayılan kapalı, [F] ile açılır)
	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(RootComponent);
	Flashlight->SetRelativeLocation(FVector(30.0f, 30.0f, 65.0f));
	Flashlight->IntensityUnits = ELightUnits::Candelas;
	Flashlight->Intensity = 140.0f;
	Flashlight->AttenuationRadius = 1800.0f;
	Flashlight->InnerConeAngle = 24.0f;
	Flashlight->OuterConeAngle = 48.0f;
	Flashlight->SetLightColor(FLinearColor(1.0f, 0.95f, 0.88f));
	Flashlight->VolumetricScatteringIntensity = 0.0f;
	Flashlight->SetCastShadows(false);
	Flashlight->SetVisibility(false);

	// SCBA oksijen maskesi nefes sesi
	SCBABreathAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SCBABreathAudio"));
	SCBABreathAudio->SetupAttachment(RootComponent);
	SCBABreathAudio->bAutoActivate = false;
	SCBABreathAudio->bAllowSpatialization = false;

	// NFPA itfaiyeci PASS güvenlik alarmı sesi
	PASSAlarmAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("PASSAlarmAudio"));
	PASSAlarmAudio->SetupAttachment(RootComponent);
	PASSAlarmAudio->bAutoActivate = false;
	PASSAlarmAudio->bAllowSpatialization = false;

	// Yüksek nabızda kalp atışı sesi
	HeartbeatAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("HeartbeatAudio"));
	HeartbeatAudio->SetupAttachment(RootComponent);
	HeartbeatAudio->bAutoActivate = false;
	HeartbeatAudio->bAllowSpatialization = false;

	// Gerçek 3D Pirinç/Alüminyum İtfaiye Hortumu Lansı (Nozul)
	HoseNozzleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HoseNozzleMesh"));
	HoseNozzleMesh->SetupAttachment(RootComponent);
	HoseNozzleMesh->SetUsingAbsoluteLocation(true);
	HoseNozzleMesh->SetUsingAbsoluteRotation(true);
	HoseNozzleMesh->SetUsingAbsoluteScale(true);
	HoseNozzleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HoseNozzleMesh->SetCastShadow(true);
	HoseNozzleMesh->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> NozzleMeshFinder(TEXT("/Game/FireSimulation/Models/SM_FireHoseNozzle.SM_FireHoseNozzle"));
	if (NozzleMeshFinder.Succeeded())
	{
		HoseNozzleMesh->SetStaticMesh(NozzleMeshFinder.Object);
	}
}

void AFirefighterCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 3D fiziksel dokuma hortum segmentlerini ve FLIR Post-Process materyalini başlat
	InitializePhysicalHoseVisuals();
	FLIRPostProcessMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Materials/M_PP_FLIR_Thermal.M_PP_FLIR_Thermal"));

	// Karakter kapsülü duvarların içinden asla geçemez
	if (GetCapsuleComponent())
	{
		GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
		GetCapsuleComponent()->BodyInstance.bUseCCD = true;
	}

	// Kamera ayarlarını kesinleştir
	if (USpringArmComponent* Boom = GetCameraBoom())
	{
		Boom->TargetArmLength = 260.0f;
		Boom->SocketOffset = FVector(0.0f, 45.0f, 45.0f);
		Boom->bDoCollisionTest = true;
		Boom->ProbeSize = 12.0f;
		Boom->CameraLagSpeed = 12.0f;
		Boom->bEnableCameraLag = true;
	}

	// Karakter modeli (Quinn/Manny) ve yürüme animasyonunu çalışma zamanında da kesinleştir
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (MeshComp->GetSkeletalMeshAsset() == nullptr)
		{
			USkeletalMesh* CharacterMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
			if (!CharacterMesh)
			{
				CharacterMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
			}
			if (CharacterMesh)
			{
				MeshComp->SetSkeletalMeshAsset(CharacterMesh);
			}
		}

		MeshComp->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
		MeshComp->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);

		// Animasyon Blueprint'ini kesin olarak bağla ve hemen başlat
		UClass* AnimBPClass = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
		if (AnimBPClass)
		{
			MeshComp->SetAnimInstanceClass(AnimBPClass);
			MeshComp->InitAnim(true);
		}

		// İtfaiyeci reflektörlü müdahale kıyafeti giydir
		ApplyFirefighterUniform();

		// İtfaiyeci kaskı, sırt oksijen tüpü (SCBA) ve ekipmanlarını donat
		SetupFirefighterEquipment();
	}

	if (GetWorld())
	{
		// 1. Operasyon yöneticisi sahnede yoksa otomatik oluştur
		bool bManagerFound = false;
		for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
		{
			bManagerFound = true;
			break;
		}

		if (!bManagerFound)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GetWorld()->SpawnActor<AFireMissionManager>(AFireMissionManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		}

		// 2. İtfaiye Aracı sahnede yoksa otomatik oluştur ve Gercekci_itfaye modelini bağla
		bool bTruckFound = false;
		for (TActorIterator<AFireTruckVehicle> It(GetWorld()); It; ++It)
		{
			bTruckFound = true;
			break;
		}

		if (!bTruckFound)
		{
			AActor* UserTruck = nullptr;
			for (TActorIterator<AActor> It(GetWorld()); It; ++It)
			{
				AActor* A = *It;
				const FString Label = A->GetActorLabel();
				const FString Name = A->GetName();
				if (Label.Contains(TEXT("Gercekci_itfaye"), ESearchCase::IgnoreCase) ||
					Name.Contains(TEXT("Gercekci_itfaye"), ESearchCase::IgnoreCase) ||
					Label.Contains(TEXT("itfaye"), ESearchCase::IgnoreCase) ||
					Name.Contains(TEXT("itfaye"), ESearchCase::IgnoreCase) ||
					Label.Contains(TEXT("itfaiye"), ESearchCase::IgnoreCase) ||
					Name.Contains(TEXT("itfaiye"), ESearchCase::IgnoreCase))
				{
					UserTruck = A;
					break;
				}
			}

			FVector TruckLoc = FVector(-4200.0f, -500.0f, 15.0f);
			FRotator TruckRot = FRotator::ZeroRotator;
			if (UserTruck)
			{
				TruckLoc = UserTruck->GetActorLocation();
				TruckRot = UserTruck->GetActorRotation();
			}

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AFireTruckVehicle* NewTruck = GetWorld()->SpawnActor<AFireTruckVehicle>(AFireTruckVehicle::StaticClass(), TruckLoc, TruckRot, SpawnParams);
			if (NewTruck && UserTruck)
			{
				NewTruck->AttachedUserTruck = UserTruck;
			}
		}

		// 3. İtfaiye Kayma Borusu & Yatakhanede Başlama: Her oynanabilir senaryo istasyon yatağından ve ihbar anından başlar!
		const FString CurrentMapName = UGameplayStatics::GetCurrentLevelName(GetWorld(), true);
		const bool bIsMainMenuMap = CurrentMapName.Equals(TEXT("Lvl_MainMenu"), ESearchCase::IgnoreCase);

		AActor* FoundBedActor = nullptr;
		AFireStationPole* FoundPoleActor = nullptr;
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
#if WITH_EDITOR
			const FString Lbl = It->GetActorLabel();
#else
			const FString Lbl = It->GetName();
#endif
			if (Lbl.Equals(TEXT("Station_Bed1"), ESearchCase::IgnoreCase)
				|| (!FoundBedActor && Lbl.Contains(TEXT("Station_Bed1"), ESearchCase::IgnoreCase) && !Lbl.Contains(TEXT("Pillow"), ESearchCase::IgnoreCase) && !Lbl.Contains(TEXT("Cover"), ESearchCase::IgnoreCase)))
			{
				FoundBedActor = *It;
			}
			if (AFireStationPole* Pole = Cast<AFireStationPole>(*It))
			{
				FoundPoleActor = Pole;
			}
		}

		if (!bIsMainMenuMap && (FoundBedActor || FoundPoleActor))
		{
			if (!FoundPoleActor)
			{
				FActorSpawnParameters SpawnParams;
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				const FVector PoleSpawnLoc = FoundBedActor
					? FVector(FoundBedActor->GetActorLocation().X + 260.0f, FoundBedActor->GetActorLocation().Y, 0.0f)
					: FVector(-4550.0f, 0.0f, 0.0f);
				FoundPoleActor = GetWorld()->SpawnActor<AFireStationPole>(AFireStationPole::StaticClass(), PoleSpawnLoc, FRotator::ZeroRotator, SpawnParams);
			}

			// Eğer haritada henüz Station_Bed1 yerleştirilmemişse direğin üst katına otomatik yatak ekle
			if (!FoundBedActor && FoundPoleActor)
			{
				if (UStaticMesh* BedMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/bedSingle.bedSingle")))
				{
					FActorSpawnParameters BedParams;
					BedParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					const FVector AutoBedLoc = FoundPoleActor->GetActorLocation() + FVector(-260.0f, 240.0f, FoundPoleActor->TopZ - 9.0f);
					if (AStaticMeshActor* AutoBed = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), AutoBedLoc, FRotator(0.0f, 0.0f, 0.0f), BedParams))
					{
						if (UStaticMeshComponent* SMC = AutoBed->GetStaticMeshComponent())
						{
							SMC->SetMobility(EComponentMobility::Movable);
							SMC->SetStaticMesh(BedMesh);
							SMC->SetWorldScale3D(FVector(0.22f, 0.22f, 0.22f));
							SMC->SetCollisionProfileName(TEXT("BlockAll"));
						}
						FoundBedActor = AutoBed;
					}
				}
			}

			// Yatak sınırlarını dinamik hesapla — aşırı büyük (1.0 ölçekli) FBX yatağı normal insan boyutuna (0.24) indirip oda içine yerleştir!
			const FVector PoleBase = FoundPoleActor ? FoundPoleActor->GetActorLocation() : FVector(-4550.0f, 0.0f, 0.0f);
			float DormFloorZ = PoleBase.Z + (FoundPoleActor ? (FoundPoleActor->TopZ - 20.0f) : 400.0f);
			{
				FHitResult DormHit;
				FCollisionQueryParams DormQ;
				DormQ.AddIgnoredActor(this);
				if (FoundBedActor) DormQ.AddIgnoredActor(FoundBedActor);
				const FVector ProbePos(PoleBase.X - 380.0f, PoleBase.Y - 260.0f, DormFloorZ + 120.0f);
				if (GetWorld()->LineTraceSingleByChannel(DormHit, ProbePos, ProbePos - FVector(0.0f, 0.0f, 260.0f), ECC_WorldStatic, DormQ))
				{
					DormFloorZ = DormHit.ImpactPoint.Z;
				}
			}

			if (FoundBedActor)
			{
				if (AStaticMeshActor* BedSMA = Cast<AStaticMeshActor>(FoundBedActor))
				{
					if (BedSMA->GetActorScale3D().GetMax() > 0.45f)
					{
						BedSMA->SetMobility(EComponentMobility::Movable);
						BedSMA->SetActorScale3D(FVector(0.24f, 0.24f, 0.24f));
						BedSMA->SetActorLocation(FVector(PoleBase.X - 420.0f, PoleBase.Y - 280.0f, DormFloorZ));
						BedSMA->SetActorRotation(FRotator(0.0f, 0.0f, 0.0f));
						if (UStaticMeshComponent* BedSMC = BedSMA->GetStaticMeshComponent())
						{
							BedSMC->UpdateComponentToWorld();
							BedSMC->UpdateBounds();
						}
					}
				}
			}

			FVector BedOrigin(PoleBase.X - 420.0f, PoleBase.Y - 280.0f, DormFloorZ + 25.0f);
			FVector BedExtent(90.0f, 45.0f, 28.0f);
			if (FoundBedActor)
			{
				FoundBedActor->GetActorBounds(false, BedOrigin, BedExtent);
			}

			// Şilte üst yüzeyinin tam Z yüksekliğini yatağa yukarıdan dik ışınla ölç!
			const float BedBottomZ = BedOrigin.Z - BedExtent.Z;
			float MattressTopZ = BedBottomZ + FMath::Clamp(BedExtent.Z * 1.15f, 34.0f, 54.0f);
			if (FoundBedActor)
			{
				FHitResult BedHit;
				FCollisionQueryParams BedQ;
				BedQ.AddIgnoredActor(this);
				if (GetWorld()->LineTraceSingleByChannel(
					BedHit,
					FVector(BedOrigin.X, BedOrigin.Y, BedOrigin.Z + BedExtent.Z + 80.0f),
					FVector(BedOrigin.X, BedOrigin.Y, BedBottomZ - 20.0f),
					ECC_Visibility,
					BedQ) && BedHit.GetActor() == FoundBedActor)
				{
					MattressTopZ = BedHit.ImpactPoint.Z;
				}
			}

			const FVector PoleTopLoc = FoundPoleActor ? (PoleBase + FVector(0.0f, 0.0f, FoundPoleActor->TopZ)) : (BedOrigin + FVector(300.0f, 0.0f, 0.0f));
			FVector DirToPole = (PoleTopLoc - BedOrigin).GetSafeNormal2D();
			if (DirToPole.IsNearlyZero())
			{
				DirToPole = FVector::ForwardVector;
			}

			// Yatağın uzun eksenine paralel yatış yönü (karakter tam yatağın ortasına uzanır, kenardan sarkmaz!)
			const FRotator BedLieRot = (BedExtent.X >= BedExtent.Y) ? FRotator(0.0f, 0.0f, 0.0f) : FRotator(0.0f, 90.0f, 0.0f);

			// Yataktan kalkış noktasını zemin taramasıyla doğrula (yatağın hemen yanında güvenli alan)
			FVector CandidateWakeLoc = BedOrigin + DirToPole * FMath::Clamp(FMath::Max(BedExtent.X, BedExtent.Y) + 85.0f, 115.0f, 165.0f);
			CandidateWakeLoc.Z = DormFloorZ + 98.0f;

			FHitResult FloorHit;
			FCollisionQueryParams FloorParams;
			FloorParams.AddIgnoredActor(this);
			if (FoundBedActor) FloorParams.AddIgnoredActor(FoundBedActor);
			if (GetWorld()->LineTraceSingleByChannel(FloorHit, CandidateWakeLoc + FVector(0.0f, 0.0f, 120.0f), CandidateWakeLoc - FVector(0.0f, 0.0f, 200.0f), ECC_WorldStatic, FloorParams))
			{
				CandidateWakeLoc.Z = FloorHit.ImpactPoint.Z + 98.0f;
			}
			else if (FoundPoleActor)
			{
				CandidateWakeLoc = PoleBase + FVector(-140.0f, 0.0f, FoundPoleActor->TopZ + 45.0f);
			}

			SavedBedWakeUpLocation = CandidateWakeLoc;
			SavedBedWakeUpRotation = DirToPole.Rotation();

			// İstasyon Teçhizat Dolabını (Kıyafet + Kask + SCBA) her senaryonun üst kat nöbet odasına akıllı zemin taramasıyla yerleştir
			bool bHasGearLocker = false;
			for (TActorIterator<AFireGearLockerActor> LockerIt(GetWorld()); LockerIt; ++LockerIt)
			{
				bHasGearLocker = true;
				break;
			}
			if (!bHasGearLocker)
			{
				// Varsa haritadaki mevcut Station_Lockers dekorunun hemen önünü baz al (Orman, Kedi, Trafik, Kimyasal haritaları)
				AActor* ExistingLockerProp = nullptr;
				for (TActorIterator<AActor> PropIt(GetWorld()); PropIt; ++PropIt)
				{
#if WITH_EDITOR
					const FString PLbl = PropIt->GetActorLabel();
#else
					const FString PLbl = PropIt->GetName();
#endif
					if (PLbl.Contains(TEXT("Station_Lockers"), ESearchCase::IgnoreCase))
					{
						ExistingLockerProp = *PropIt;
						break;
					}
				}

				TArray<FVector> LockerCandidates;
				if (ExistingLockerProp)
				{
					const FVector EL = ExistingLockerProp->GetActorLocation();
					const FVector ToRoom = (BedOrigin - EL).GetSafeNormal2D();
					LockerCandidates.Add(FVector(EL.X + ToRoom.X * 75.0f, EL.Y + ToRoom.Y * 75.0f, DormFloorZ));
					LockerCandidates.Add(FVector(EL.X, EL.Y - 90.0f, DormFloorZ));
				}
				// Standart apartman & istasyon koğuşu aday konumları (yatak ve direk arası)
				LockerCandidates.Add(FVector(PoleBase.X - 240.0f, PoleBase.Y - 310.0f, DormFloorZ));
				LockerCandidates.Add(FVector((BedOrigin.X + PoleBase.X) * 0.5f, BedOrigin.Y + 170.0f, DormFloorZ));
				LockerCandidates.Add(FVector(BedOrigin.X + 190.0f, BedOrigin.Y, DormFloorZ));
				LockerCandidates.Add(FVector(PoleBase.X - 220.0f, PoleBase.Y + 240.0f, DormFloorZ));

				FVector ChosenLockerPos(PoleBase.X - 240.0f, PoleBase.Y - 310.0f, DormFloorZ);
				for (const FVector& Cand : LockerCandidates)
				{
					// Direk boşluğundan uzak ve üst kat zemini gerçekten altında olan ilk güvenli noktayı seç
					if (FVector::Dist2D(Cand, PoleBase) < 150.0f) continue;
					FHitResult LHit;
					FCollisionQueryParams LQ;
					LQ.AddIgnoredActor(this);
					if (FoundBedActor) LQ.AddIgnoredActor(FoundBedActor);
					if (ExistingLockerProp) LQ.AddIgnoredActor(ExistingLockerProp);
					if (GetWorld()->LineTraceSingleByChannel(LHit, FVector(Cand.X, Cand.Y, DormFloorZ + 120.0f), FVector(Cand.X, Cand.Y, DormFloorZ - 120.0f), ECC_WorldStatic, LQ)
						&& LHit.ImpactPoint.Z > 240.0f)
					{
						ChosenLockerPos = FVector(Cand.X, Cand.Y, LHit.ImpactPoint.Z);
						break;
					}
				}

				const FVector FaceDir = (BedOrigin - ChosenLockerPos).GetSafeNormal2D();
				const FRotator LockerRot = FaceDir.IsNearlyZero() ? FRotator(0.0f, 65.0f, 0.0f) : FaceDir.Rotation();
				FActorSpawnParameters LockerParams;
				LockerParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				GetWorld()->SpawnActor<AFireGearLockerActor>(AFireGearLockerActor::StaticClass(), ChosenLockerPos, LockerRot, LockerParams);
			}

			// Karakter başlangıçta istasyon nöbet kıyafetinde (kasksız & SCBA tüpsüz) — dolaptan giyinecek!
			bHasEquippedTurnoutGear = false;
			ApplyStationDutyUniform();
			SetGearComponentsVisibility(false, false);

			// Karakteri tam yatağın merkezinde, şiltenin hemen üstünde sırtüstü yatır!
			bIsSleepingInBed = true;
			const FVector LieLoc(BedOrigin.X, BedOrigin.Y, MattressTopZ + 22.0f);
			SetActorLocationAndRotation(LieLoc, BedLieRot, false, nullptr, ETeleportType::TeleportPhysics);

			// Yataktayken kamerayı oda içinde, yatağı ve direği görecek açıda tut
			if (USpringArmComponent* Boom = GetCameraBoom())
			{
				Boom->TargetArmLength = 165.0f;
				Boom->SocketOffset = FVector(0.0f, 0.0f, 68.0f);
			}

			if (GetMesh())
			{
				GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
				GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 90.0f));
			}

			if (GetCharacterMovement())
			{
				GetCharacterMovement()->DisableMovement();
				GetCharacterMovement()->Velocity = FVector::ZeroVector;
			}

			if (APlayerController* PC = Cast<APlayerController>(GetController()))
			{
				PC->SetControlRotation(FRotator(-28.0f, SavedBedWakeUpRotation.Yaw, 0.0f));
			}
		}
		else
		{
			bIsSleepingInBed = false;

			// Yatakhane olmayan özel haritalarda da (Ana Menü hariç) kıyafet dolabını oyuncunun yakınına koy!
			if (!bIsMainMenuMap && GetWorld())
			{
				bool bHasGearLocker = false;
				for (TActorIterator<AFireGearLockerActor> LockerIt(GetWorld()); LockerIt; ++LockerIt)
				{
					bHasGearLocker = true;
					break;
				}
				if (!bHasGearLocker)
				{
					FVector LockerPos = GetActorLocation() + GetActorForwardVector() * 210.0f;
					FHitResult GHit;
					FCollisionQueryParams GQ;
					GQ.AddIgnoredActor(this);
					if (GetWorld()->LineTraceSingleByChannel(GHit, LockerPos + FVector(0.0f, 0.0f, 150.0f), LockerPos - FVector(0.0f, 0.0f, 350.0f), ECC_WorldStatic, GQ))
					{
						LockerPos.Z = GHit.ImpactPoint.Z;
					}
					const FRotator LockerRot = (GetActorLocation() - LockerPos).GetSafeNormal2D().Rotation();
					FActorSpawnParameters LockerParams;
					LockerParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					GetWorld()->SpawnActor<AFireGearLockerActor>(AFireGearLockerActor::StaticClass(), LockerPos, LockerRot, LockerParams);
				}

				bHasEquippedTurnoutGear = false;
				ApplyStationDutyUniform();
				SetGearComponentsVisibility(false, false);
			}

			if (USpringArmComponent* Boom = GetCameraBoom())
			{
				Boom->TargetArmLength = 260.0f;
				Boom->SocketOffset = FVector(0.0f, 45.0f, 45.0f);
			}
			if (GetCharacterMovement())
			{
				GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			}
		}

		// 5. Oyuncu HUD'ını AFireSimulationHUD olarak bağla
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->ClientSetHUD(AFireSimulationHUD::StaticClass());
		}
	}

	// Her haritanın kendi ışık tasarımı korunur; yalnızca aşırı yüksek değerler varsa güvenli sınıra çekilir
	if (GetWorld())
	{
		for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
		{
			if (UDirectionalLightComponent* LightComp = It->GetComponentByClass<UDirectionalLightComponent>())
			{
				if (LightComp->Intensity > 1.8f)
				{
					LightComp->SetIntensity(1.45f);
				}
			}
		}
		for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
		{
			if (USkyLightComponent* SkyComp = It->GetComponentByClass<USkyLightComponent>())
			{
				if (SkyComp->Intensity > 0.55f)
				{
					SkyComp->SetIntensity(0.40f);
				}
			}
		}
	}

	// Elde taşınan yangın tüpü kaldırıldı — başlangıçta gizli nozul hazırla, yalnızca İtfaiye Aracından [R] ile hortum çekilince aktif olur!
	if (GetWorld() && !EquippedExtinguisher)
	{
		UClass* ExtinguisherClassToSpawn = DefaultExtinguisherClass ? DefaultExtinguisherClass.Get() : AFireExtinguisher::StaticClass();
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		AFireExtinguisher* NewExtinguisher = GetWorld()->SpawnActor<AFireExtinguisher>(ExtinguisherClassToSpawn, GetActorTransform(), SpawnParams);
		if (NewExtinguisher)
		{
			EquipExtinguisher(NewExtinguisher);
			if (NewExtinguisher->ExtinguisherMesh)
			{
				NewExtinguisher->ExtinguisherMesh->SetVisibility(false);
			}
			NewExtinguisher->SetActorHiddenInGame(false);
		}
	}
}

void AFirefighterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AFirefighterCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Fener ışığını kameranın / oyuncunun baktığı yöne çevir
	if (Flashlight)
	{
		Flashlight->SetWorldRotation(GetControlRotation());
	}

	// Kazazede / ağır hortum / eğilme durumuna göre gerçekçi hareket hızı
	UpdateMovementSpeed();

	if (AxeCooldown > 0.0f)
	{
		AxeCooldown -= DeltaTime;
	}
	if (RadioMessageTimer > 0.0f)
	{
		RadioMessageTimer -= DeltaTime;
	}

	// Araç etkileşim bekleme süresini azalt
	if (VehicleInteractCooldown > 0.0f)
	{
		VehicleInteractCooldown -= DeltaTime;
	}

	// 0. Yatakta Uyurken [T] (veya Space) Tuşu ile Yataktan Kalkılır; fareyle etrafa bakılabilir
	if (bIsSleepingInBed)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			float MouseX = 0.0f;
			float MouseY = 0.0f;
			PC->GetInputMouseDelta(MouseX, MouseY);
			if (MouseX != 0.0f || MouseY != 0.0f)
			{
				DoLook(MouseX, -MouseY);
			}

			if (PC->WasInputKeyJustPressed(EKeys::T) || PC->WasInputKeyJustPressed(EKeys::SpaceBar))
			{
				WakeUpFromBed();
			}
		}
		return;
	}

	// Doğrudan Donanım Seviyesinde Tuş ve Hareket Kontrolü (%100 Garantili)
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		// 1. W, A, S, D ile Karakter Hareketi
		float ForwardInput = 0.0f;
		float RightInput = 0.0f;

		if (PC->IsInputKeyDown(EKeys::W)) ForwardInput += 1.0f;
		if (PC->IsInputKeyDown(EKeys::S)) ForwardInput -= 1.0f;
		if (PC->IsInputKeyDown(EKeys::D)) RightInput += 1.0f;
		if (PC->IsInputKeyDown(EKeys::A)) RightInput -= 1.0f;

		if (ForwardInput != 0.0f || RightInput != 0.0f)
		{
			DoMove(RightInput, ForwardInput);
		}

		// 2. Fare ile Serbest Kamera Döndürme
		float MouseX = 0.0f;
		float MouseY = 0.0f;
		PC->GetInputMouseDelta(MouseX, MouseY);
		if (MouseX != 0.0f || MouseY != 0.0f)
		{
			DoLook(MouseX, -MouseY);
		}

		// 3. Boşluk (SpaceBar) ile Zıplama
		if (PC->WasInputKeyJustPressed(EKeys::SpaceBar))
		{
			DoJumpStart();
		}

		// 4. Sol Fare Tuşu: Aktif ekipmana göre Püskürtme veya Balta Saldırısı
		if (ActiveTool == EFirefighterTool::FireAxe)
		{
			if (bIsSprayingExtinguisher)
			{
				StopExtinguishAction();
			}
			if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
			{
				SwingFireAxe();
			}
		}
		else if (!bAutoDemoActive)
		{
			if (PC->IsInputKeyDown(EKeys::LeftMouseButton))
			{
				if (!bIsSprayingExtinguisher)
				{
					StartExtinguishAction();
				}
			}
			else if (bIsSprayingExtinguisher)
			{
				StopExtinguishAction();
			}
		}

		// 4b. Ekipman Seçimi (1: Söndürücü, 2: Balta, 3/N: Termal Kamera), Eğilme (LeftControl), Telsiz (G)
		if (PC->WasInputKeyJustPressed(EKeys::One))
		{
			SelectTool(EFirefighterTool::Extinguisher);
		}
		if (PC->WasInputKeyJustPressed(EKeys::Two))
		{
			SelectTool(EFirefighterTool::FireAxe);
		}
		if (PC->WasInputKeyJustPressed(EKeys::Three) || PC->WasInputKeyJustPressed(EKeys::N))
		{
			ToggleThermalCamera();
		}
		if (PC->WasInputKeyJustPressed(EKeys::LeftControl))
		{
			ToggleLowCrouch();
		}
		if (PC->WasInputKeyJustPressed(EKeys::G))
		{
			TriggerRadioReport();
		}

		// 5. F, Q veya üst kattayken E Tuşu: İtfaiye Borusundan Aşağı Yavaşça Kayma VEYA Fener/Nozul
		const bool bPressedPoleKey = PC->WasInputKeyJustPressed(EKeys::F) || PC->WasInputKeyJustPressed(EKeys::Q);
		if (bPressedPoleKey)
		{
			bool bSlidOnPole = false;
			if (GetActorLocation().Z > 180.0f && GetWorld())
			{
				for (TActorIterator<AFireStationPole> PoleIt(GetWorld()); PoleIt; ++PoleIt)
				{
					if (FVector::Dist2D(GetActorLocation(), PoleIt->GetActorLocation()) < 360.0f)
					{
						PoleIt->StartSlide(this);
						bSlidOnPole = true;
						break;
					}
				}
			}

			// Eğer borunun yanında değilse: F -> fener, Q -> hortum nozul maddesi (Su/Köpük/Kuru Toz) değiştir!
			if (!bSlidOnPole)
			{
				if (PC->WasInputKeyJustPressed(EKeys::F))
				{
					ToggleFlashlight();
				}
				else if (PC->WasInputKeyJustPressed(EKeys::Q))
				{
					CycleHoseNozzleAgent();
				}
			}
		}

		// 5b. B Tuşu: Her zaman hortum nozul maddesini (Su / Köpük / Kuru Toz) değiştir
		if (PC->WasInputKeyJustPressed(EKeys::B))
		{
			CycleHoseNozzleAgent();
		}

		// 5b2. X Tuşu veya Fare Tekerleği: Nozul Püskürtme Modu (Düz Tazyik Jet <-> Geniş Sis Perdesi Fog)
		if (PC->WasInputKeyJustPressed(EKeys::X) ||
			PC->WasInputKeyJustPressed(EKeys::MouseScrollUp) ||
			PC->WasInputKeyJustPressed(EKeys::MouseScrollDown))
		{
			ToggleNozzleSprayPattern();
		}

		// 5b3. T Tuşu (yatakta değilken): Kapı El / Isı Testi (Backdraft kontrolü)
		if (!bIsSleepingInBed && PC->WasInputKeyJustPressed(EKeys::T))
		{
			PerformDoorHeatCheck();
		}

		// 5b4. C Tuşu (yaya iken): Eldivenle SCBA kask vizöründeki buğu ve isi temizle!
		if (!bIsSleepingInBed && PC->WasInputKeyJustPressed(EKeys::C))
		{
			WipeVisorWithGlove();
		}

		// 5b5. P Tuşu: İtfaiye Aracı Pompa Basıncı Kademesi (8 / 12 / 16 Bar)
		if (!bIsSleepingInBed && PC->WasInputKeyJustPressed(EKeys::P) && GetWorld())
		{
			AFireTruckVehicle* TargetTruck = ConnectedFireTruck;
			if (!TargetTruck)
			{
				for (TActorIterator<AFireTruckVehicle> TIt(GetWorld()); TIt; ++TIt)
				{
					if (FVector::Dist2D(GetActorLocation(), TIt->GetActorLocation()) < 850.0f)
					{
						TargetTruck = *TIt;
						break;
					}
				}
			}
			if (TargetTruck)
			{
				TargetTruck->CyclePumpPressureStage();
			}
		}

		// 5b6. U Tuşu: Sokak Yangın Hidrantına 3D Besleme Hortumu Bağla / Sök
		if (!bIsSleepingInBed && PC->WasInputKeyJustPressed(EKeys::U) && GetWorld())
		{
			AFireTruckVehicle* TargetTruck = ConnectedFireTruck;
			if (!TargetTruck)
			{
				for (TActorIterator<AFireTruckVehicle> TIt(GetWorld()); TIt; ++TIt)
				{
					if (FVector::Dist2D(GetActorLocation(), TIt->GetActorLocation()) < 1600.0f)
					{
						TargetTruck = *TIt;
						break;
					}
				}
			}
			if (TargetTruck)
			{
				TargetTruck->ToggleHydrantSupplyConnection();
			}
		}

		// 5c. J Tuşu: Rehber / İpucu Zorluk Seviyesini değiştir (Yeni Başlayan / Gerçekçi / Uzman)
		if (PC->WasInputKeyJustPressed(EKeys::J) && GetWorld())
		{
			for (TActorIterator<AFireMissionManager> MgrIt(GetWorld()); MgrIt; ++MgrIt)
			{
				MgrIt->CycleGuidanceLevel();
				break;
			}
		}

		// 5d. H Tuşu (yaya iken): Orman hayvanlarını güvenli bölgeye yönlendirme korna/bağırma sinyali!
		if (PC->WasInputKeyJustPressed(EKeys::H))
		{
			TriggerAnimalHerdingSignal();
		}

		// 6. E Tuşu: Araçlara Binme / Kurtarma / Ekipman Alma (Asla borudan kaymaz)
		if (PC->WasInputKeyJustPressed(EKeys::E))
		{
			InteractWithNearbyExtinguisher();
		}

		// 7. R Tuşu: Hortumu İtfaiye Aracından Çek / İkinci R ile Olduğu Yere Bırak / Yerdeki Hortumu Tekrar Al!
		if (PC->WasInputKeyJustPressed(EKeys::R))
		{
			if (bHasTruckHose)
			{
				// İkinci kez R -> Hortum ucunu bulunduğu yere bırak!
				StopExtinguishAction();
				bHasTruckHose = false;
				bHoseDroppedOnGround = true;
				// Zemine tam oturması için aşağı doğru iz sür
				FVector DropPos = GetActorLocation() - FVector(0.0f, 0.0f, 82.0f);
				if (GetWorld())
				{
					FHitResult FloorHit;
					FCollisionQueryParams FloorQ;
					FloorQ.AddIgnoredActor(this);
					if (GetWorld()->LineTraceSingleByChannel(FloorHit, GetActorLocation(), GetActorLocation() - FVector(0.0f, 0.0f, 220.0f), ECC_Visibility, FloorQ))
					{
						DropPos = FloorHit.ImpactPoint + FVector(0.0f, 0.0f, 6.0f);
					}
				}
				DroppedHoseLocation = DropPos;
				if (EquippedExtinguisher && EquippedExtinguisher->ExtinguisherMesh)
				{
					EquippedExtinguisher->ExtinguisherMesh->SetVisibility(false);
				}
				if (GEngine)
				{
					GEngine->AddOnScreenDebugMessage(6, 3.5f, FColor::Yellow,
						TEXT("🧯 [HORTUM YERE BIRAKILDI] Tekrar almak için pirinç lansın yanına gelip [R] tuşuna basın!"));
				}
			}
			else if (bHoseDroppedOnGround && ConnectedFireTruck && FVector::Dist2D(GetActorLocation(), DroppedHoseLocation) < 340.0f)
			{
				// Yere bırakılmış hortum ucunun yanındayken R -> Hortumu yerden tekrar al!
				bHoseDroppedOnGround = false;
				bHasTruckHose = true;
				bHoseValveOpen = true;
				ActiveTool = EFirefighterTool::Extinguisher;
				if (EquippedExtinguisher)
				{
					EquippedExtinguisher->SetActorHiddenInGame(false);
					if (EquippedExtinguisher->ExtinguisherMesh)
					{
						EquippedExtinguisher->ExtinguisherMesh->SetVisibility(false);
					}
				}
				if (GEngine)
				{
					GEngine->AddOnScreenDebugMessage(6, 3.0f, FColor::Emerald,
						TEXT("💧 [HORTUM YERDEN ALINDI] Yüksek basınçlı su hattı tekrar elinizde! Sol Tık ile söndürün!"));
				}
			}
			else
			{
				// Araç yanındayken R -> İtfaiye aracından hortumu çek!
				bool bConnectedToTruck = false;
				if (GetWorld())
				{
					for (TActorIterator<AFireTruckVehicle> TruckIt(GetWorld()); TruckIt; ++TruckIt)
					{
						AFireTruckVehicle* Truck = *TruckIt;
						if (!Truck) continue;
						const float DistToTruck = FVector::Dist2D(GetActorLocation(), Truck->GetActorLocation());
						if (DistToTruck < 780.0f)
						{
							EquipFireHoseFromTruck(Truck);
							bHoseDroppedOnGround = false;
							bHoseValveOpen = true;
							HoseCornerAnchors.Empty();
							if (EquippedExtinguisher)
							{
								EquippedExtinguisher->SetActorHiddenInGame(false);
								if (EquippedExtinguisher->ExtinguisherMesh)
								{
									EquippedExtinguisher->ExtinguisherMesh->SetVisibility(false);
								}
								EquippedExtinguisher->Refill(EquippedExtinguisher->MaxCapacity);
							}
							bConnectedToTruck = true;
							break;
						}
					}
				}
				if (!bConnectedToTruck && GEngine)
				{
					GEngine->AddOnScreenDebugMessage(6, 3.0f, FColor::Yellow,
						bHoseDroppedOnGround
							? TEXT("🚒 Yere bıraktığınız hortum ucuna (veya İtfaiye Aracına) yaklaşıp [R] tuşuna basın!")
							: TEXT("🚒 Hortumu çekmek için İtfaiye Aracına yaklaşın ve [R] tuşuna basın!"));
				}
			}
		}

		// 8. Ses Kontrolü: V veya [-] ile Sesi Azalt, B veya [+] ile Sesi Artır, M ile Sustur
		if (PC->WasInputKeyJustPressed(EKeys::V) || PC->WasInputKeyJustPressed(EKeys::Hyphen) || PC->WasInputKeyJustPressed(EKeys::Subtract))
		{
			UFireAudioHelper::AdjustMasterVolume(-0.1f, GetWorld());
			if (GEngine)
			{
				const float Vol = UFireAudioHelper::GetMasterVolume() * 100.0f;
				GEngine->AddOnScreenDebugMessage(15, 1.8f, FColor::Cyan, FString::Printf(TEXT("🔉 [SES AZALTILDI] Seviye: %%%.0f"), Vol));
			}
		}
		if (PC->WasInputKeyJustPressed(EKeys::B) || PC->WasInputKeyJustPressed(EKeys::Equals) || PC->WasInputKeyJustPressed(EKeys::Add))
		{
			UFireAudioHelper::AdjustMasterVolume(+0.1f, GetWorld());
			if (GEngine)
			{
				const float Vol = UFireAudioHelper::GetMasterVolume() * 100.0f;
				GEngine->AddOnScreenDebugMessage(15, 1.8f, FColor::Cyan, FString::Printf(TEXT("🔊 [SES ARTIRILDI] Seviye: %%%.0f"), Vol));
			}
		}
		if (PC->WasInputKeyJustPressed(EKeys::M))
		{
			UFireAudioHelper::ToggleMute(GetWorld());
			if (GEngine)
			{
				const bool bMuted = UFireAudioHelper::IsMuted();
				GEngine->AddOnScreenDebugMessage(15, 2.0f, bMuted ? FColor::Red : FColor::Green,
					bMuted ? TEXT("🔇 [SES SUSTURULDU - MUTED]") : TEXT("🔊 [SES AÇILDI - UNMUTED]"));
			}
		}

		// 9. TAB Tuşu: Görev Panelini Küçült / Büyüt (Kullanıcı İsteği)
		if (PC->WasInputKeyJustPressed(EKeys::Tab))
		{
			if (AFireSimulationHUD* HUD = Cast<AFireSimulationHUD>(PC->GetHUD()))
			{
				HUD->ToggleMissionPanel();
			}
		}
	}

	// Yüksek Basınçlı Yangın Hortumu: Gerçek 3D Fiziksel Spline Hortum + Köşe Sarma + Zemin Teması + Pirinç Lans!
	if ((bHasTruckHose || bHoseDroppedOnGround) && ConnectedFireTruck && GetWorld())
	{
		UpdatePhysicalFireHose(DeltaTime);
	}
	else
	{
		HidePhysicalFireHose();
	}

	// Sağlık, ısı, oksijen ve SCBA nefes güncellemesi + Kapı ısı testi bakış kontrolü
	UpdateLookedAtDoorCheck(DeltaTime);
	UpdateVitalsAndEnvironment(DeltaTime);
}

void AFirefighterCharacter::EquipExtinguisher(AFireExtinguisher* NewExtinguisher)
{
	if (!NewExtinguisher)
	{
		return;
	}

	EquippedExtinguisher = NewExtinguisher;
	EquippedExtinguisher->SetOwner(this);

	// Karakterin hareketine veya kameraya ASLA engel olmaması için collision'ı tamamen kapat
	EquippedExtinguisher->SetActorEnableCollision(false);
	if (EquippedExtinguisher->ExtinguisherMesh)
	{
		EquippedExtinguisher->ExtinguisherMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		EquippedExtinguisher->ExtinguisherMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	}

	// Karakterin el soketine tak
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		FName SocketToUse = MeshComp->DoesSocketExist(WeaponAttachSocket) ? WeaponAttachSocket : FName(TEXT("hand_r"));
		EquippedExtinguisher->AttachToComponent(MeshComp, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketToUse);
		EquippedExtinguisher->SetActorRelativeRotation(FRotator(0.0f, 90.0f, -90.0f));
	}
}

void AFirefighterCharacter::StartExtinguishAction()
{
	if (!bHasTruckHose)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(6, 2.5f, FColor::Yellow,
				TEXT("🚒 [HORTUM GEREKLİ] İtfaiye aracının yanına gidip [R] tuşuyla yüksek basınçlı yangın hortumunu çekin!"));
		}
		return;
	}
	if (!bHoseValveOpen)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(6, 2.0f, FColor::Orange,
				TEXT("🔒 [VANA KAPALI] Su püskürtmek için [R] tuşuyla hortum vanasını açın!"));
		}
		return;
	}

	bIsSprayingExtinguisher = true;
	if (EquippedExtinguisher)
	{
		EquippedExtinguisher->SetActorHiddenInGame(false);
		if (EquippedExtinguisher->ExtinguisherMesh)
		{
			EquippedExtinguisher->ExtinguisherMesh->SetVisibility(false);
		}
		EquippedExtinguisher->StartSpray();
	}
}

void AFirefighterCharacter::StopExtinguishAction()
{
	bIsSprayingExtinguisher = false;
	if (EquippedExtinguisher)
	{
		EquippedExtinguisher->StopSpray();
	}
}

void AFirefighterCharacter::ToggleFlashlight()
{
	if (Flashlight)
	{
		Flashlight->ToggleVisibility();
		if (GEngine)
		{
			const FString Msg = Flashlight->IsVisible() ? TEXT("🔦 [FENER: AÇIK]") : TEXT("🔦 [FENER: KAPALI]");
			GEngine->AddOnScreenDebugMessage(5, 2.0f, FColor::Yellow, Msg);
		}
	}
}

void AFirefighterCharacter::InteractWithNearbyExtinguisher()
{
	// 1. Zaten bir kazazede taşınıyorsa, E tuşu ile yere bırakılabilir
	if (AssistedVictim)
	{
		AssistedVictim->StopAssisting();
		AssistedVictim = nullptr;
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(7, 3.0f, FColor::Yellow, TEXT("🚑 Kazazede yere bırakıldı. Tekrar [E] basarak destek olabilirsiniz."));
		}
		return;
	}

	// 2. Zaten ilk yardım çantası taşınıyorsa, E tuşu ile yere bırakılabilir
	if (CarriedMedKit)
	{
		CarriedMedKit->Drop();
		CarriedMedKit = nullptr;
		return;
	}

	if (!GetWorld())
	{
		return;
	}

	// 2.-1: İstasyon Teçhizat Dolabı (Kıyafet + Kask + SCBA Giyinme)
	for (TActorIterator<AFireGearLockerActor> LockerIt(GetWorld()); LockerIt; ++LockerIt)
	{
		AFireGearLockerActor* Locker = *LockerIt;
		if (Locker && !Locker->bGearTaken && !Locker->bIsDressing)
		{
			if (FVector::Dist2D(GetActorLocation(), Locker->GetActorLocation()) <= Locker->InteractionRadiusCm)
			{
				Locker->StartEquippingGear(this);
				return;
			}
		}
	}

	// 2.0: Kilitli / Sıkışmış Apartman Giriş Kapısı Etkileşimi (Kamyon yakına park edilmiş olsa bile kapı önceliklidir!)
	for (TActorIterator<ABreachDoorActor> DoorIt(GetWorld()); DoorIt; ++DoorIt)
	{
		ABreachDoorActor* BreachDoor = *DoorIt;
		if (BreachDoor && !BreachDoor->bIsBreached)
		{
			if (FVector::Dist2D(GetActorLocation(), BreachDoor->GetDoorCenterWorldLocation()) <= BreachDoor->InteractionRadiusCm)
			{
				BreachDoor->TryOpenOrRattle(this);
				return;
			}
		}
	}

	// 2.A: İtfaiye Aracı Etkileşimi: Kullanıcının 'Gercekci_itfaye' modeline veya AFireTruckVehicle'a binme (E Tuşu)
	// Araçtan indikten sonra hemen geri binmeyi önleyen cooldown kontrolü
	if (VehicleInteractCooldown <= 0.0f)
	{
		for (TActorIterator<AFireTruckVehicle> TruckIt(GetWorld()); TruckIt; ++TruckIt)
		{
			AFireTruckVehicle* Truck = *TruckIt;
			if (!Truck || Truck->bIsDriven)
			{
				continue;
			}

			float DistToTruck = FVector::Dist(GetActorLocation(), Truck->GetActorLocation());
			if (Truck->AttachedUserTruck)
			{
				const float DistToUserTruck = FVector::Dist(GetActorLocation(), Truck->AttachedUserTruck->GetActorLocation());
				DistToTruck = FMath::Min(DistToTruck, DistToUserTruck);
			}

			// HUD ipucu (600 cm) ile birebir uyumlu biniş menzili
			if (DistToTruck < 600.0f)
			{
				Truck->EnterVehicle(this);
				return;
			}
		}
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionShape SphereShape = FCollisionShape::MakeSphere(250.0f);
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bHit = GetWorld()->OverlapMultiByChannel(
		Overlaps,
		GetActorLocation(),
		FQuat::Identity,
		ECC_WorldDynamic,
		SphereShape,
		QueryParams
	);

	if (bHit)
	{
		// 3. Yakında Ana Elektrik Şalteri var mı?
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AElectricPanelActor* Panel = Cast<AElectricPanelActor>(Overlap.GetActor());
			if (Panel && !Panel->bIsPowerCut)
			{
				Panel->Interact(this);
				return;
			}
		}

		// 4. Yakında Doğalgaz Vanası var mı?
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AGasValveActor* Valve = Cast<AGasValveActor>(Overlap.GetActor());
			if (Valve && !Valve->bIsGasCut)
			{
				Valve->Interact(this);
				return;
			}
		}

		// 5. Yakında İlk Yardım Çantası var mı?
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AEmergencyMedKitActor* MedKit = Cast<AEmergencyMedKitActor>(Overlap.GetActor());
			if (MedKit && MedKit->KitState == EMedKitState::OnGround)
			{
				MedKit->Interact(this);
				return;
			}
		}

		// 6. Yakında kurtarılmayı bekleyen kazazede var mı? Koluna gir ve destek ol!
		for (const FOverlapResult& Overlap : Overlaps)
		{
			ACivilianVictim* Victim = Cast<ACivilianVictim>(Overlap.GetActor());
			if (Victim && !Victim->bIsRescued && !Victim->bIsBeingAssisted)
			{
				Victim->StartAssisting(this);
				AssistedVictim = Victim;
				return;
			}
		}

		// 7. Yakındaki başka yangın söndürücüyü kuşan
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AFireExtinguisher* FoundExtinguisher = Cast<AFireExtinguisher>(Overlap.GetActor());
			if (FoundExtinguisher && FoundExtinguisher != EquippedExtinguisher)
			{
				EquipExtinguisher(FoundExtinguisher);
				break;
			}
		}
	}
}

void AFirefighterCharacter::ApplyFirefighterUniform()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}

	auto SetupDynamicMaterial = [MeshComp](int32 SlotIdx, const FString& DefaultMatPath) -> UMaterialInstanceDynamic*
	{
		UMaterialInterface* ExistingMat = MeshComp->GetMaterial(SlotIdx);
		if (!ExistingMat)
		{
			ExistingMat = LoadObject<UMaterialInterface>(nullptr, *DefaultMatPath);
			if (ExistingMat)
			{
				MeshComp->SetMaterial(SlotIdx, ExistingMat);
			}
		}

		UMaterialInstanceDynamic* DMI = Cast<UMaterialInstanceDynamic>(MeshComp->GetMaterial(SlotIdx));
		if (!DMI && ExistingMat)
		{
			DMI = MeshComp->CreateDynamicMaterialInstance(SlotIdx, ExistingMat);
		}
		return DMI;
	};

	auto LoadTexture = [](const FString& RelPath) -> UTexture2D*
	{
		const FString FullPath = FPaths::Combine(FPaths::ProjectContentDir(), RelPath);
		if (FPaths::FileExists(FullPath))
		{
			return FImageUtils::ImportFileAsTexture2D(FullPath);
		}
		return nullptr;
	};

	auto ApplyTurnoutTexture = [](UMaterialInstanceDynamic* Mat, UTexture2D* DiffuseTex, UTexture2D* NormalTex, const FLinearColor& EmissiveGlow, float GlowPower)
	{
		if (!Mat) return;

		// Gerçek itfaiyeci Nomex ripstop ve reflektör bant doku assetlerini bağla
		if (DiffuseTex)
		{
			Mat->SetTextureParameterValue(FName(TEXT("Base Texture")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("BaseTexture")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("Diffuse")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("Texture")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("Base Color")), DiffuseTex);
			Mat->SetTextureParameterValue(FName(TEXT("BaseColor")), DiffuseTex);
		}

		if (NormalTex)
		{
			Mat->SetTextureParameterValue(FName(TEXT("BNormal")), NormalTex);
			Mat->SetTextureParameterValue(FName(TEXT("Normal")), NormalTex);
			Mat->SetTextureParameterValue(FName(TEXT("NormalMap")), NormalTex);
		}

		// Dokudaki gerçek kumaş lifleri, metal fermuarlar ve reflektörlerin tam net görünmesi için nötr ton
		Mat->SetVectorParameterValue(FName(TEXT("Paint Tint")), FLinearColor::White);
		Mat->SetVectorParameterValue(FName(TEXT("Tint")), FLinearColor::White);
		Mat->SetVectorParameterValue(FName(TEXT("BaseColor")), FLinearColor::White);
		Mat->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor::White);

		// Duman altında güvenlik reflektörlerinin parlama efekti
		Mat->SetVectorParameterValue(FName(TEXT("EmissiveColor")), EmissiveGlow);
		Mat->SetScalarParameterValue(FName(TEXT("EmissivePower")), GlowPower);

		// Yanmaz Nomex / Kevlar ağır hizmet kumaş dokusu
		Mat->SetScalarParameterValue(FName(TEXT("Roughness")), 0.85f);
		Mat->SetScalarParameterValue(FName(TEXT("Metallic")), 0.0f);
		Mat->SetScalarParameterValue(FName(TEXT("MetalPaintRoughness")), 0.85f);
		Mat->SetScalarParameterValue(FName(TEXT("MetalPaintMetallic")), 0.0f);
	};

	// 1. Üst Tulum / Müdahale Ceketi (Slot 0):
	// Koyu lacivert ağır hizmet Nomex kumaş + neon-sarı/gümüş 3'lü reflektör şeritleri
	UMaterialInstanceDynamic* UpperDynMat = SetupDynamicMaterial(0, TEXT("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_01.MI_Quinn_01"));
	UTexture2D* JacketTex = LoadTexture(TEXT("FireSimulation/Textures/T_Firefighter_Upper_D.png"));
	UTexture2D* JacketNormal = LoadTexture(TEXT("FireSimulation/Textures/T_Firefighter_Upper_N.png"));
	ApplyTurnoutTexture(UpperDynMat, JacketTex, JacketNormal, FLinearColor(0.55f, 0.72f, 0.08f), 0.22f);

	// 2. Alt Tulum Pantolonu ve İtfaiyeci Çizmeleri (Slot 1):
	// Koyu lacivert pantolon + diz/paça neon-sarı/gümüş reflektör şeritleri + siyah itfaiye çizmesi
	UMaterialInstanceDynamic* LowerDynMat = SetupDynamicMaterial(1, TEXT("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_02.MI_Quinn_02"));
	UTexture2D* PantsTex = LoadTexture(TEXT("FireSimulation/Textures/T_Firefighter_Lower_D.png"));
	UTexture2D* PantsNormal = LoadTexture(TEXT("FireSimulation/Textures/T_Firefighter_Lower_N.png"));
	ApplyTurnoutTexture(LowerDynMat, PantsTex, PantsNormal, FLinearColor(0.55f, 0.72f, 0.08f), 0.20f);
}

void AFirefighterCharacter::SetupFirefighterEquipment()
{
	USkeletalMeshComponent* CharacterMesh = GetMesh();
	if (!CharacterMesh)
	{
		return;
	}

	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* CylMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	auto MakeMat = [&](const FLinearColor& Col, float Met, float Rough) -> UMaterialInstanceDynamic*
	{
		if (!BaseMat) return nullptr;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (M)
		{
			M->SetVectorParameterValue(FName(TEXT("Color")), Col);
			M->SetScalarParameterValue(FName(TEXT("Metallic")), Met);
			M->SetScalarParameterValue(FName(TEXT("Roughness")), Rough);
		}
		return M;
	};

	UMaterialInstanceDynamic* RedHelmetMat = MakeMat(FLinearColor(0.84f, 0.04f, 0.04f), 0.25f, 0.20f);
	UMaterialInstanceDynamic* BlackGearMat = MakeMat(FLinearColor(0.03f, 0.035f, 0.045f), 0.15f, 0.55f);
	UMaterialInstanceDynamic* ShieldSilverMat = MakeMat(FLinearColor(0.86f, 0.88f, 0.92f), 0.75f, 0.25f);
	UMaterialInstanceDynamic* VisorMat = MakeMat(FLinearColor(0.05f, 0.08f, 0.12f), 0.35f, 0.08f);
	UMaterialInstanceDynamic* RadioBlueMat = MakeMat(FLinearColor(0.05f, 0.38f, 0.88f), 0.10f, 0.35f);
	UMaterialInstanceDynamic* TankSlateMat = MakeMat(FLinearColor(0.10f, 0.12f, 0.16f), 0.60f, 0.32f);

	auto AttachPart = [&](const TCHAR* CompName, FName SocketName, UStaticMesh* PartMesh, UMaterialInterface* Mat, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bIsHelmetPart)
	{
		if (!PartMesh) return;
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, CompName);
		Comp->SetupAttachment(CharacterMesh, SocketName);
		Comp->SetStaticMesh(PartMesh);
		Comp->SetRelativeLocation(Loc);
		Comp->SetRelativeRotation(Rot);
		Comp->SetRelativeScale3D(Scale);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCastShadow(false);
		if (Mat) Comp->SetMaterial(0, Mat);
		Comp->RegisterComponent();
		if (bIsHelmetPart)
		{
			HelmetGearComponents.Add(Comp);
		}
		else
		{
			SCBAGearComponents.Add(Comp);
		}
	};

	HelmetGearComponents.Empty();
	SCBAGearComponents.Empty();

	// 1. KIRMIZI İTFAİYE KASKI + ÖN ARMA ("57") + SCBA YÜZ MASKESİ (head soketi)
	if (CharacterMesh->DoesSocketExist(TEXT("head")))
	{
		// Kırmızı kask kubbesi
		AttachPart(TEXT("FF_HelmetDome"), TEXT("head"), SphereMesh, RedHelmetMat,
			FVector(12.0f, 0.0f, 0.0f), FRotator::ZeroRotator, FVector(0.25f, 0.24f, 0.27f), true);
		// Geniş kırmızı kask siperliği (kenarlık)
		AttachPart(TEXT("FF_HelmetBrim"), TEXT("head"), CylMesh, RedHelmetMat,
			FVector(6.5f, -2.5f, 0.0f), FRotator(0.0f, 0.0f, 90.0f), FVector(0.32f, 0.36f, 0.025f), true);
		// Ön siyah kalkan plakası + gümüş 57 çerçevesi
		AttachPart(TEXT("FF_HelmetShield"), TEXT("head"), CubeMesh, BlackGearMat,
			FVector(14.5f, 12.8f, 0.0f), FRotator(0.0f, 0.0f, -12.0f), FVector(0.11f, 0.02f, 0.09f), true);
		AttachPart(TEXT("FF_HelmetBadge"), TEXT("head"), CubeMesh, ShieldSilverMat,
			FVector(14.5f, 13.8f, 0.0f), FRotator(0.0f, 0.0f, -12.0f), FVector(0.06f, 0.01f, 0.06f), true);
		// SCBA tam yüz cam maskesi & solunum regülatörü
		AttachPart(TEXT("FF_SCBAMask"), TEXT("head"), SphereMesh, VisorMat,
			FVector(3.5f, 9.5f, 0.0f), FRotator::ZeroRotator, FVector(0.15f, 0.12f, 0.16f), false);
		AttachPart(TEXT("FF_SCBARegulator"), TEXT("head"), CylMesh, BlackGearMat,
			FVector(-1.5f, 14.5f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.065f, 0.065f, 0.07f), false);
	}

	// 2. DİKEY SCBA SIRT OKSİJEN TÜPÜ + GÖĞÜS FENERİ + OMUZ TELSİZİ (spine_03 soketi — SKM_Quinn'de X ekseni yukarı, Y öne bakar!)
	const FName SpineSocket = CharacterMesh->DoesSocketExist(TEXT("spine_03")) ? TEXT("spine_03") : TEXT("spine_02");
	if (CharacterMesh->DoesSocketExist(SpineSocket))
	{
		// Sırt plaka & DİKEY SCBA oksijen tüpü (Pitch=90 ile silindir Z ekseni kemik X yukarı eksenine hizalanır!)
		AttachPart(TEXT("FF_SCBABackplate"), SpineSocket, CubeMesh, BlackGearMat,
			FVector(4.0f, -15.5f, 0.0f), FRotator::ZeroRotator, FVector(0.36f, 0.06f, 0.24f), false);
		AttachPart(TEXT("FF_SCBATank"), SpineSocket, CylMesh, TankSlateMat,
			FVector(4.0f, -22.5f, 0.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.14f, 0.14f, 0.42f), false);
		AttachPart(TEXT("FF_SCBAValve"), SpineSocket, CylMesh, ShieldSilverMat,
			FVector(27.0f, -22.5f, 0.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.05f, 0.05f, 0.08f), false);

		// Sağ göğüste kırmızı acil müdahale feneri (Referans Görsel 3)
		AttachPart(TEXT("FF_ChestFlashlight"), SpineSocket, CylMesh, RedHelmetMat,
			FVector(6.0f, 15.0f, 10.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.045f, 0.045f, 0.13f), false);
		// Sol omuzda mavi telsiz mikrofonu (Referans Görsel 3)
		AttachPart(TEXT("FF_ShoulderRadio"), SpineSocket, CubeMesh, RadioBlueMat,
			FVector(14.0f, 13.5f, -10.0f), FRotator(0.0f, 15.0f, 20.0f), FVector(0.075f, 0.045f, 0.065f), false);
	}
}

void AFirefighterCharacter::ApplyStationDutyUniform()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp) return;

	// SkeletalMesh uyumlu sade istasyon kıyafeti (reflektörlü itfaiye tulumu henüz giyilmemiş)
	if (UMaterialInterface* M0 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_01.MI_Quinn_01")))
	{
		MeshComp->SetMaterial(0, M0);
	}
	if (UMaterialInterface* M1 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_02.MI_Quinn_02")))
	{
		MeshComp->SetMaterial(1, M1);
	}
}

void AFirefighterCharacter::SetGearComponentsVisibility(bool bShowSCBA, bool bShowHelmet)
{
	for (UStaticMeshComponent* Comp : SCBAGearComponents)
	{
		if (IsValid(Comp)) Comp->SetVisibility(bShowSCBA);
	}
	for (UStaticMeshComponent* Comp : HelmetGearComponents)
	{
		if (IsValid(Comp)) Comp->SetVisibility(bShowHelmet);
	}
}

void AFirefighterCharacter::EquipTurnoutGearStage(int32 Stage)
{
	if (Stage >= 1)
	{
		// 1. Aşama: Reflektörlü yanmaz itfaiye tulumu
		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			if (UMaterialInterface* M0 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_01.MI_Quinn_01")))
			{
				MeshComp->SetMaterial(0, M0);
			}
			if (UMaterialInterface* M1 = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_02.MI_Quinn_02")))
			{
				MeshComp->SetMaterial(1, M1);
			}
		}
		ApplyFirefighterUniform();
	}
	if (Stage >= 2)
	{
		// 2. Aşama: SCBA Oksijen Tüpü + Maske + Telsiz + Fener
		SetGearComponentsVisibility(true, Stage >= 3);
	}
	if (Stage >= 3)
	{
		// 3. Aşama: Kırmızı itfaiye kaskı -> Operasyona tam hazır!
		SetGearComponentsVisibility(true, true);
		bHasEquippedTurnoutGear = true;
	}
}

void AFirefighterCharacter::EquipFireHoseFromTruck(AFireTruckVehicle* Truck)
{
	ConnectedFireTruck = Truck;
	bHasTruckHose = true;
	ActiveTool = EFirefighterTool::Extinguisher;

	if (!EquippedExtinguisher && GetWorld())
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		AFireExtinguisher* NewExt = GetWorld()->SpawnActor<AFireExtinguisher>(AFireExtinguisher::StaticClass(), GetActorTransform(), SpawnParams);
		if (NewExt)
		{
			EquipExtinguisher(NewExt);
		}
	}

	if (EquippedExtinguisher)
	{
		EquippedExtinguisher->ConnectToFireTruckPump(Truck);
		EquippedExtinguisher->Refill(5000.0f);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(8, 4.0f, FColor::Cyan,
			TEXT("💧 [İTFAİYE HORTUMU BAĞLANDI]\nAraç su & köpük pompasına bağlandınız!\n[Q] veya [B] ile SU / KÖPÜK / KURU TOZ seçebilirsiniz!"));
	}
}

void AFirefighterCharacter::CycleHoseNozzleAgent()
{
	if (!EquippedExtinguisher || !bHasTruckHose)
	{
		return;
	}

	const EExtinguisherAgentType NewAgent = EquippedExtinguisher->CycleNozzleAgent();
	const FString AgentName = UFireClassificationDataAsset::GetAgentShortName(NewAgent);

	if (USoundWave* ClickSnd = UFireAudioHelper::GetRadioStaticSound())
	{
		UGameplayStatics::PlaySound2D(this, ClickSnd, 0.35f * UFireAudioHelper::GetEffectiveVolume(), 1.35f);
	}

	if (GEngine)
	{
		const FColor MsgCol = (NewAgent == EExtinguisherAgentType::Foam) ? FColor(255, 250, 200)
			: ((NewAgent == EExtinguisherAgentType::DryChemicalPowder) ? FColor::Yellow : FColor::Cyan);
		GEngine->AddOnScreenDebugMessage(9, 2.5f, MsgCol,
			FString::Printf(TEXT("🔧 [NOZUL MADDE SEÇİMİ] Aktif Söndürücü: %s"), *AgentName));
	}
}

void AFirefighterCharacter::TriggerAnimalHerdingSignal()
{
	UWorld* World = GetWorld();
	if (!World) return;

	if (USoundWave* HornSnd = UFireAudioHelper::GetHerdingHornSound())
	{
		UGameplayStatics::PlaySoundAtLocation(this, HornSnd, GetActorLocation(), 0.95f * UFireAudioHelper::GetEffectiveVolume());
	}

	FVector SafeTarget = GetActorLocation() + GetActorForwardVector() * 1400.0f;
	for (TActorIterator<AEvacuationZone> ZoneIt(World); ZoneIt; ++ZoneIt)
	{
		SafeTarget = ZoneIt->GetActorLocation();
		break;
	}

	int32 GuidedCount = 0;
	for (TActorIterator<AForestAnimalActor> AnimIt(World); AnimIt; ++AnimIt)
	{
		if (FVector::Dist2D(GetActorLocation(), AnimIt->GetActorLocation()) <= 2400.0f)
		{
			if (AnimIt->AIState != EForestAnimalAIState::Dead && AnimIt->AIState != EForestAnimalAIState::Rescued)
			{
				AnimIt->ReceiveHerdingSignal(GetActorLocation(), SafeTarget);
				GuidedCount++;
			}
		}
	}

	if (GEngine)
	{
		if (GuidedCount > 0)
		{
			GEngine->AddOnScreenDebugMessage(84, 3.5f, FColor::Emerald,
				FString::Printf(TEXT("📣 [HAYVAN YÖNLENDİRME SİNYALİ] %d hayvan güvenli tahliye bölgesine yönlendirildi!"), GuidedCount));
		}
		else
		{
			GEngine->AddOnScreenDebugMessage(84, 2.5f, FColor::Yellow,
				TEXT("📣 [YÖNLENDİRME SİNYALİ] Yakında yönlendirilecek orman hayvanı bulunamadı."));
		}
	}
}

void AFirefighterCharacter::WakeUpFromBed()
{
	if (!bIsSleepingInBed)
	{
		return;
	}

	bIsSleepingInBed = false;

	if (USpringArmComponent* Boom = GetCameraBoom())
	{
		Boom->TargetArmLength = 260.0f;
		Boom->SocketOffset = FVector(0.0f, 45.0f, 45.0f);
	}

	if (GetMesh())
	{
		GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
		GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	}

	// Yatağın hemen yanındaki güvenli zemin üzerinde ayağa kalk (tüm 5 haritada dinamik!)
	const FVector TargetWakeLoc = !SavedBedWakeUpLocation.IsNearlyZero()
		? SavedBedWakeUpLocation
		: (GetActorLocation() + FVector(120.0f, 0.0f, 25.0f));
	SetActorLocationAndRotation(TargetWakeLoc, SavedBedWakeUpRotation, false, nullptr, ETeleportType::TeleportPhysics);

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}

	// Erken kalkıldıysa ihbar alarmını da hemen başlat
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AFireMissionManager> It(World); It; ++It)
		{
			if (!It->bIsDispatchActive)
			{
				It->TriggerDispatchAlarm();
			}
			break;
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(55, 6.0f, FColor::Emerald,
			TEXT("🚨 [YATAKTAN KALKTINIZ!] Koridordaki itfaiye borusuna gidin, [F] ile garaja inip araca binin!"));
	}
}

void AFirefighterCharacter::UpdateMovementSpeed()
{
	if (!GetCharacterMovement())
	{
		return;
	}

	float TargetSpeed = NormalWalkSpeed;
	if (AssistedVictim != nullptr)
	{
		TargetSpeed = CarryVictimWalkSpeed;
	}
	else if (bIsCrouchingLow)
	{
		TargetSpeed = CrouchWalkSpeed;
	}
	else if (bHasTruckHose || CarriedMedKit != nullptr)
	{
		TargetSpeed = HeavyHoseWalkSpeed;
	}

	// Sağlık veya dayanıklılık (stamina) çok düştüğünde gerçekçi yorgunluk yavaşlaması
	if (Health < 30.0f)
	{
		TargetSpeed *= 0.78f;
	}
	if (StaminaPercent < 20.0f)
	{
		TargetSpeed *= 0.76f;
	}

	GetCharacterMovement()->MaxWalkSpeed = TargetSpeed;
}

void AFirefighterCharacter::UpdateVitalsAndEnvironment(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	float MaxNearbyHeat = 0.0f;
	float NearbySmoke = 0.0f;
	float NearbySteam = 0.0f;

	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		const float Dist = FVector::Dist(GetActorLocation(), It->GetActorLocation());
		if (Dist < 720.0f && It->SteamVisibilityIntensity > 0.01f)
		{
			const float SteamProximity = FMath::Clamp(1.0f - (Dist / 720.0f), 0.0f, 1.0f);
			NearbySteam = FMath::Max(NearbySteam, It->SteamVisibilityIntensity * SteamProximity);
		}

		if (It->IsExtinguished())
		{
			continue;
		}

		if (Dist < 520.0f)
		{
			const float HeatFactor = FMath::Pow(1.0f - (Dist / 520.0f), 1.3f) * It->GetIntensityRatio();
			MaxNearbyHeat = FMath::Max(MaxNearbyHeat, HeatFactor * It->TemperatureCelsius);
		}
		if (Dist < 950.0f)
		{
			NearbySmoke = FMath::Max(NearbySmoke, It->GetSmokeVisibilityFactor() * FMath::Clamp(1.0f - (Dist / 950.0f), 0.1f, 1.0f));
		}
	}

	SteamVeilIntensity = FMath::FInterpTo(SteamVeilIntensity, NearbySteam, DeltaTime, 5.5f);

	// Duman altında eğilmek (Crouch) %55, Geniş Sis Perdesi (Fog) ısı kalkanı ekstra %65 ısı koruması sağlar!
	const float CrouchProtection = bIsCrouchingLow ? 0.45f : 1.0f;
	const float FogShield = (EquippedExtinguisher) ? EquippedExtinguisher->GetFogHeatShieldProtection() : 0.0f;
	const float HeatProtection = CrouchProtection * (1.0f - FogShield);
	const bool bEffectivelyInSmoke = bIsInSmokeZone || (NearbySmoke > 0.18f);

	// 1. Vücut sıcaklığı güncellemesi
	if (MaxNearbyHeat > 60.0f)
	{
		const float TargetTemp = FMath::Clamp(37.0f + (MaxNearbyHeat * 0.11f) * HeatProtection, 37.0f, 95.0f);
		BodyTemperature = FMath::FInterpTo(BodyTemperature, TargetTemp, DeltaTime, 0.8f);
	}
	else
	{
		BodyTemperature = FMath::Max(37.0f, BodyTemperature - (CoolingRecoveryRate * DeltaTime));
	}

	// 2. Oksijen tüpü ve SCBA nefes sesi (Yüksek nabızda hava tüketimi +%25 artar!)
	const float HeartAirFactor = FMath::Lerp(1.0f, 1.28f, FMath::Clamp((HeartRateBPM - 95.0f) / 85.0f, 0.0f, 1.0f));
	if (bEffectivelyInSmoke)
	{
		const float Drain = OxygenDepletionRate * FMath::Max(0.4f, NearbySmoke) * CrouchProtection * HeartAirFactor;
		OxygenPercent = FMath::Max(0.0f, OxygenPercent - Drain * DeltaTime);

		if (SCBABreathAudio)
		{
			if (!SCBABreathAudio->GetSound())
			{
				SCBABreathAudio->SetSound(UFireAudioHelper::GetSCBABreathSound());
			}
			const float BreathStress = FMath::Clamp((HeartRateBPM - 80.0f) / 95.0f, 0.0f, 1.0f);
			SCBABreathAudio->SetVolumeMultiplier(FMath::Lerp(0.24f, 0.45f, BreathStress) * UFireAudioHelper::GetEffectiveVolume());
			SCBABreathAudio->SetPitchMultiplier(FMath::Lerp(0.95f, 1.25f, BreathStress));
			if (!SCBABreathAudio->IsPlaying() && OxygenPercent > 0.0f)
			{
				SCBABreathAudio->Play();
			}
		}

		if (OxygenPercent <= 0.0f)
		{
			Health = FMath::Max(0.0f, Health - (SmokeNoOxygenDamageRate * DeltaTime));
			OnOxygenDepleted.Broadcast(this);
		}
	}
	else
	{
		// Temiz havada oksijen yavaşça yenilenir ve SCBA nefes sesi susar
		OxygenPercent = FMath::Min(MaxOxygenPercent, OxygenPercent + 4.0f * DeltaTime);
		if (SCBABreathAudio && SCBABreathAudio->IsPlaying())
		{
			SCBABreathAudio->Stop();
		}
	}

	// 3. Aşırı ısı hasarı
	if (BodyTemperature > MaxSafeTemperature)
	{
		const float OverheatRatio = FMath::Clamp((BodyTemperature - MaxSafeTemperature) / 25.0f, 0.2f, 2.0f);
		Health = FMath::Max(0.0f, Health - (HeatDamageRate * OverheatRatio * DeltaTime));
	}
	else if (!bEffectivelyInSmoke && Health < MaxHealth && Health > 0.0f)
	{
		Health = FMath::Min(MaxHealth, Health + 1.2f * DeltaTime);
	}

	// 4. Yorgunluk (Stamina) & Kalp Atış Hızı (BPM) Fizyolojisi (Aşama 3)
	if (VisorWipeCooldown > 0.0f)
	{
		VisorWipeCooldown = FMath::Max(0.0f, VisorWipeCooldown - DeltaTime);
	}
	const float MoveSpeed2D = GetVelocity().Size2D();
	const bool bHeavyEffort = (AssistedVictim != nullptr && MoveSpeed2D > 40.0f)
		|| (bHasTruckHose && bIsSprayingExtinguisher)
		|| (bHasTruckHose && MoveSpeed2D > 260.0f);

	if (bHeavyEffort)
	{
		const float DrainStam = (AssistedVictim != nullptr) ? 5.8f : (bIsSprayingExtinguisher ? 3.2f : 2.1f);
		StaminaPercent = FMath::Max(0.0f, StaminaPercent - DrainStam * DeltaTime);
	}
	else
	{
		const float RecovStam = bEffectivelyInSmoke ? 4.2f : 8.5f;
		StaminaPercent = FMath::Min(100.0f, StaminaPercent + RecovStam * DeltaTime);
	}

	const float HeatStress = FMath::Clamp((BodyTemperature - 37.0f) / 35.0f, 0.0f, 1.0f);
	const float OxyStress = FMath::Clamp((50.0f - OxygenPercent) / 50.0f, 0.0f, 1.0f);
	const float FatigueStress = FMath::Clamp((100.0f - StaminaPercent) / 100.0f, 0.0f, 1.0f);
	const float TargetBPM = FMath::Clamp(74.0f + (HeatStress * 48.0f) + (OxyStress * 42.0f) + (FatigueStress * 36.0f) + (MoveSpeed2D > 120.0f ? 14.0f : 0.0f), 70.0f, 188.0f);
	HeartRateBPM = FMath::FInterpTo(HeartRateBPM, TargetBPM, DeltaTime, 1.4f);

	if (HeartbeatAudio)
	{
		if (HeartRateBPM > 132.0f && !bIsSleepingInBed)
		{
			if (!HeartbeatAudio->GetSound())
			{
				HeartbeatAudio->SetSound(UFireAudioHelper::GetHeartbeatSound());
			}
			const float HeartAlpha = FMath::Clamp((HeartRateBPM - 132.0f) / 52.0f, 0.0f, 1.0f);
			HeartbeatAudio->SetVolumeMultiplier(FMath::Lerp(0.18f, 0.55f, HeartAlpha) * UFireAudioHelper::GetEffectiveVolume());
			HeartbeatAudio->SetPitchMultiplier(FMath::Clamp(HeartRateBPM / 75.0f, 1.2f, 2.35f));
			if (!HeartbeatAudio->IsPlaying())
			{
				HeartbeatAudio->Play();
			}
		}
		else if (HeartbeatAudio->IsPlaying())
		{
			HeartbeatAudio->Stop();
		}
	}

	// 5. SCBA Kask Vizörü Buğulanması & İs Birikimi
	if (SteamVeilIntensity > 0.10f || BodyTemperature > 48.0f || HeartRateBPM > 142.0f)
	{
		const float FogGain = (SteamVeilIntensity * 0.24f) + (HeatStress * 0.045f) + (HeartRateBPM > 142.0f ? 0.022f : 0.0f);
		VisorFogAmount = FMath::Clamp(VisorFogAmount + FogGain * DeltaTime, 0.0f, 0.85f);
	}
	else
	{
		VisorFogAmount = FMath::Max(0.0f, VisorFogAmount - 0.06f * DeltaTime);
	}

	if (bEffectivelyInSmoke && NearbySmoke > 0.25f)
	{
		VisorSootAmount = FMath::Clamp(VisorSootAmount + (0.014f * NearbySmoke * DeltaTime), 0.0f, 0.65f);
	}

	// 6. NFPA PASS Güvenlik Alarmı (Oksijen <= %25, Sağlık <= %25 veya tehlike bölgesinde 14 sn hareketsizlik)
	if (!bIsSleepingInBed && (bEffectivelyInSmoke || MaxNearbyHeat > 65.0f) && MoveSpeed2D < 15.0f && !bIsSprayingExtinguisher)
	{
		MotionlessHazardSeconds += DeltaTime;
	}
	else
	{
		MotionlessHazardSeconds = FMath::Max(0.0f, MotionlessHazardSeconds - DeltaTime * 3.0f);
	}

	bool bTriggerPASS = false;
	PASSAlarmReason.Empty();
	if (!bIsSleepingInBed)
	{
		if (OxygenPercent <= 25.0f)
		{
			bTriggerPASS = true;
			PASSAlarmReason = TEXT("DUSUK OKSIJEN (<%25) — TEMIZ HAVAYA CIKIN!");
		}
		else if (Health <= 25.0f)
		{
			bTriggerPASS = true;
			PASSAlarmReason = TEXT("KRITIK SAGLIK — ACIL TAHLIYE!");
		}
		else if (MotionlessHazardSeconds >= 14.0f)
		{
			bTriggerPASS = true;
			PASSAlarmReason = TEXT("HAREKETSIZLIK ALGILANDI — HAREKET EDIN!");
		}
	}
	bIsPASSAlarmActive = bTriggerPASS;

	if (PASSAlarmAudio)
	{
		if (bIsPASSAlarmActive)
		{
			if (!PASSAlarmAudio->GetSound())
			{
				PASSAlarmAudio->SetSound(UFireAudioHelper::GetPASSAlarmSound());
			}
			PASSAlarmAudio->SetVolumeMultiplier(0.42f * UFireAudioHelper::GetEffectiveVolume());
			if (!PASSAlarmAudio->IsPlaying())
			{
				PASSAlarmAudio->Play();
			}
		}
		else if (PASSAlarmAudio->IsPlaying())
		{
			PASSAlarmAudio->Stop();
		}
	}

	// 7. FLIR Termal Kamera Aktifse Canlı Nokta Termometresi & Hedef CustomDepth Güncelle
	if (bIsThermalVisionActive)
	{
		UpdateThermalTargetsAndSpotTemp();
	}
}

void AFirefighterCharacter::SelectTool(EFirefighterTool NewTool)
{
	if (ActiveTool == NewTool)
	{
		return;
	}

	StopExtinguishAction();
	ActiveTool = NewTool;

	if (EquippedExtinguisher)
	{
		EquippedExtinguisher->SetActorHiddenInGame(false);
		if (EquippedExtinguisher->ExtinguisherMesh)
		{
			EquippedExtinguisher->ExtinguisherMesh->SetVisibility(!bHasTruckHose && ActiveTool == EFirefighterTool::Extinguisher);
		}
	}

	if (GEngine)
	{
		const FString ToolName = (ActiveTool == EFirefighterTool::FireAxe)
			? TEXT("🪓 İTFAİYE BALTASI SEÇİLDİ [Sol Tık: Kapı / Engel Kır]")
			: TEXT("🧯 YANGIN SÖNDÜRÜCÜ / HORTUM SEÇİLDİ [Sol Tık: Püskürt]");
		GEngine->AddOnScreenDebugMessage(61, 3.0f, FColor::Cyan, ToolName);
	}
}

void AFirefighterCharacter::ToggleThermalCamera()
{
	bIsThermalVisionActive = !bIsThermalVisionActive;

	// 1. Gerçek Post-Process FLIR Ironbow Materyalini doğrudan karakter kamerasına uygula (tüm 6 haritada çalışır!)
	if (UCameraComponent* Cam = GetFollowCamera())
	{
		Cam->PostProcessBlendWeight = 1.0f;
		if (FLIRPostProcessMaterial)
		{
			if (bIsThermalVisionActive)
			{
				Cam->AddOrUpdateBlendable(FLIRPostProcessMaterial, 1.0f);
			}
			else
			{
				Cam->RemoveBlendable(FLIRPostProcessMaterial);
			}
		}
	}

	// 2. Kazazede ve Yangınların CustomDepth termal imzalarını aç / kapa (duman arkasından parlasın!)
	if (GetWorld())
	{
		for (TActorIterator<ACivilianVictim> CivIt(GetWorld()); CivIt; ++CivIt)
		{
			if (CivIt->VictimSkeletalMesh)
			{
				CivIt->VictimSkeletalMesh->SetRenderCustomDepth(bIsThermalVisionActive && !CivIt->bIsRescued);
			}
		}
		for (TActorIterator<AFireActor> FireIt(GetWorld()); FireIt; ++FireIt)
		{
			if (FireIt->BaseMesh)
			{
				FireIt->BaseMesh->SetRenderCustomDepth(bIsThermalVisionActive && !FireIt->IsExtinguished());
			}
		}
	}

	if (bIsThermalVisionActive)
	{
		UpdateThermalTargetsAndSpotTemp();
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(62, 3.0f, bIsThermalVisionActive ? FColor::Cyan : FColor::Silver,
			bIsThermalVisionActive
				? TEXT("📡 [FLIR TERMAL KAMERA AÇIK] Ironbow ısı haritası, gizli korlar ve duman arkası kazazedeler aktif!")
				: TEXT("📡 [FLIR TERMAL KAMERA KAPALI] Normal görüşe dönüldü."));
	}
}

void AFirefighterCharacter::WipeVisorWithGlove()
{
	if (VisorWipeCooldown > 0.0f)
	{
		return;
	}
	VisorWipeCooldown = 1.2f;
	VisorFogAmount = 0.0f;
	VisorSootAmount = 0.0f;
	SteamVeilIntensity = FMath::Min(SteamVeilIntensity, 0.15f);

	if (USoundWave* WipeSnd = UFireAudioHelper::GetPoleSlideSound())
	{
		UGameplayStatics::PlaySound2D(this, WipeSnd, 0.32f * UFireAudioHelper::GetEffectiveVolume(), 1.55f);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(68, 2.2f, FColor::Cyan,
			TEXT("🧤 [VİZÖR TEMİZLENDİ] Eldivenle kask camındaki buğu ve is silindi."));
	}
}

void AFirefighterCharacter::UpdateThermalTargetsAndSpotTemp()
{
	ThermalSpotTemperatureC = 22.0f;
	if (!GetWorld())
	{
		return;
	}

	FVector ViewLoc;
	FRotator ViewRot;
	if (AController* Ctrl = GetController())
	{
		Ctrl->GetPlayerViewPoint(ViewLoc, ViewRot);
	}
	else
	{
		return;
	}

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (EquippedExtinguisher) Params.AddIgnoredActor(EquippedExtinguisher);

	const FVector TraceEnd = ViewLoc + ViewRot.Vector() * 2600.0f;
	FVector SamplePoint = TraceEnd;
	if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLoc, TraceEnd, ECC_Visibility, Params))
	{
		SamplePoint = Hit.ImpactPoint;
	}

	// Baktığımız noktaya en yakın alev / köz / kazazede ısı imzasını oku (kapalı kapı arkasını bile okur!)
	for (TActorIterator<AFireActor> FireIt(GetWorld()); FireIt; ++FireIt)
	{
		if (FireIt->IsExtinguished()) continue;
		const float Dist = FVector::Dist(SamplePoint, FireIt->GetActorLocation());
		if (Dist < 550.0f)
		{
			const float Prox = FMath::Clamp(1.0f - (Dist / 550.0f), 0.15f, 1.0f);
			const float SrcTemp = FireIt->IsSmoldering() ? FireIt->EmberHeatCelsius : FireIt->TemperatureCelsius;
			ThermalSpotTemperatureC = FMath::Max(ThermalSpotTemperatureC, FMath::Lerp(22.0f, SrcTemp, Prox));
		}
	}
	for (TActorIterator<ACivilianVictim> CivIt(GetWorld()); CivIt; ++CivIt)
	{
		if (CivIt->bIsRescued) continue;
		if (CivIt->VictimSkeletalMesh)
		{
			CivIt->VictimSkeletalMesh->SetRenderCustomDepth(true);
		}
		if (FVector::Dist(SamplePoint, CivIt->GetActorLocation()) < 160.0f)
		{
			ThermalSpotTemperatureC = FMath::Max(ThermalSpotTemperatureC, 36.8f);
		}
	}
}

void AFirefighterCharacter::SwingFireAxe()
{
	if (AxeCooldown > 0.0f || !GetWorld())
	{
		return;
	}

	AxeCooldown = 0.65f;

	FVector ViewLoc;
	FRotator ViewRot;
	if (AController* Ctrl = GetController())
	{
		Ctrl->GetPlayerViewPoint(ViewLoc, ViewRot);
	}
	else
	{
		ViewLoc = GetActorLocation() + FVector(0, 0, 60.0f);
		ViewRot = GetActorRotation();
	}

	const FVector TraceEnd = ViewLoc + (ViewRot.Vector() * AxeReachDistance);
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (EquippedExtinguisher) Params.AddIgnoredActor(EquippedExtinguisher);

	if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLoc, TraceEnd, ECC_Visibility, Params))
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor)
		{
			// 0. Çöken Tavan Kirişi / Yapısal Enkaz Parçalama (Aşama 2)
			if (AStructuralDebrisActor* Debris = Cast<AStructuralDebrisActor>(HitActor))
			{
				Debris->ApplyAxeHit(Hit.ImpactPoint);
				return;
			}

			// 0b. Kilitli Apartman Giriş Kapısı (Baltayla kademeli kırma - 3 darbe)
			if (ABreachDoorActor* BreachDoor = Cast<ABreachDoorActor>(HitActor))
			{
				if (!BreachDoor->bIsBreached)
				{
					BreachDoor->ApplyAxeHit(Hit.ImpactPoint);
					return;
				}
			}

#if WITH_EDITOR
			const FString Label = HitActor->GetActorLabel();
#else
			const FString Label = HitActor->GetName();
#endif
			if (Label.Contains(TEXT("Door"), ESearchCase::IgnoreCase) && !Label.Contains(TEXT("Doorway"), ESearchCase::IgnoreCase))
			{
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), Hit.ImpactPoint, 1.25f);

				// Kapıyı kır ve geçişi aç
				HitActor->SetActorEnableCollision(false);
				HitActor->SetActorHiddenInGame(true);

				// Kapı arkasındaki kapalı odada oksijeni düşük & soğutulmamış yangın varsa Backdraft patlaması!
				for (TActorIterator<AFireActor> FireIt(GetWorld()); FireIt; ++FireIt)
				{
					if (FireIt->HasBackdraftRisk() &&
						FVector::Dist(FireIt->GetActorLocation(), Hit.ImpactPoint) < 620.0f)
					{
						FireIt->TriggerBackdraft();
						break;
					}
				}

				if (GEngine)
				{
					GEngine->AddOnScreenDebugMessage(63, 4.0f, FColor::Orange,
						FString::Printf(TEXT("🪓 [KAPI KIRILDI!] %s balta ile açıldı!"), *Label));
				}
				return;
			}
			else if (Label.Contains(TEXT("Window"), ESearchCase::IgnoreCase))
			{
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetGlassBreakSound(), Hit.ImpactPoint, 1.2f);
				HitActor->SetActorEnableCollision(false);
				HitActor->SetActorHiddenInGame(true);

				// Taktik havalandırma sistemine kaydet (dumanı açar, aktif alev varsa taze oksijenle besler!)
				for (TActorIterator<AFireMissionManager> MgrIt(GetWorld()); MgrIt; ++MgrIt)
				{
					MgrIt->RegisterVentilationOpening(Hit.ImpactPoint);
					break;
				}
				return;
			}
		}
	}

	// Boşa veya sert yüzeye balta darbesi sesi
	UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), GetActorLocation() + GetActorForwardVector() * 80.0f, 0.55f, 1.25f);
}

void AFirefighterCharacter::ToggleLowCrouch()
{
	bIsCrouchingLow = !bIsCrouchingLow;

	if (USpringArmComponent* Boom = GetCameraBoom())
	{
		Boom->SocketOffset.Z = bIsCrouchingLow ? 10.0f : 45.0f;
	}
	if (GetMesh())
	{
		GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, bIsCrouchingLow ? -118.0f : -96.0f));
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(64, 2.5f, FColor::Cyan,
			bIsCrouchingLow
				? TEXT("🧎 [EĞİLME AKTİF] Duman tabakasının altında ilerliyorsunuz (Oksijen/Isı koruması +%55).")
				: TEXT("🧍 [AYAKTA] Normal yürüyüşe dönüldü."));
	}
}

void AFirefighterCharacter::TriggerRadioReport()
{
	if (!GetWorld())
	{
		return;
	}

	UGameplayStatics::PlaySound2D(this, UFireAudioHelper::GetRadioStaticSound(), 0.9f * UFireAudioHelper::GetEffectiveVolume());

	AFireMissionManager* Manager = nullptr;
	for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
	{
		Manager = *It;
		break;
	}

	if (Manager)
	{
		const int32 RemFires = FMath::Max(0, Manager->TotalFires - Manager->ExtinguishedFires);
		const int32 RemCivs = FMath::Max(0, Manager->TotalCivilians - Manager->RescuedCivilians);
		LastRadioMessage = FString::Printf(
			TEXT("📻 MERKEZ: Ekip-1 anlaşıldı! Kalan %d yangın, %d sivil. %s %s"),
			RemFires, RemCivs,
			Manager->bGasCut ? TEXT("Gaz kapalı.") : TEXT("DİKKAT: Gaz vanası açık!"),
			Manager->bElectricCut ? TEXT("Elektrik kesildi.") : TEXT("Şalter açık!"));
	}
	else
	{
		LastRadioMessage = TEXT("📻 MERKEZ: Ekip-1 sinyal net, operasyona devam edin!");
	}

	RadioMessageTimer = 6.5f;
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(65, 6.5f, FColor::Yellow, LastRadioMessage);
	}
}

void AFirefighterCharacter::InitializePhysicalHoseVisuals()
{
	UStaticMesh* HoseSegMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Models/SM_HoseSegment.SM_HoseSegment"));
	UMaterialInterface* HoseBaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Materials/M_FireHose_Canvas.M_FireHose_Canvas"));
	if (HoseBaseMat)
	{
		HoseCanvasDynMat = UMaterialInstanceDynamic::Create(HoseBaseMat, this);
	}

	if (HoseNozzleMesh && !HoseNozzleMesh->GetStaticMesh())
	{
		if (UStaticMesh* NozMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Models/SM_FireHoseNozzle.SM_FireHoseNozzle")))
		{
			HoseNozzleMesh->SetStaticMesh(NozMesh);
		}
	}

	if (!HoseSegMesh)
	{
		return;
	}

	PhysicalHoseSegments.Empty();
	for (int32 i = 0; i < NumPhysicalHoseSegments; ++i)
	{
		USplineMeshComponent* Seg = NewObject<USplineMeshComponent>(this, *FString::Printf(TEXT("PhysicalFireHoseSeg_%d"), i));
		if (!Seg)
		{
			continue;
		}
		Seg->SetMobility(EComponentMobility::Movable);
		Seg->SetStaticMesh(HoseSegMesh);
		Seg->SetForwardAxis(ESplineMeshAxis::X, false);
		Seg->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Seg->SetCastShadow(true);
		Seg->SetUsingAbsoluteLocation(true);
		Seg->SetUsingAbsoluteRotation(true);
		Seg->SetUsingAbsoluteScale(true);
		if (HoseCanvasDynMat)
		{
			Seg->SetMaterial(0, HoseCanvasDynMat);
		}
		Seg->SetupAttachment(RootComponent);
		Seg->RegisterComponent();
		Seg->SetVisibility(false);
		PhysicalHoseSegments.Add(Seg);
	}
}

FVector AFirefighterCharacter::GetNozzleTipWorldLocation() const
{
	if (HoseNozzleMesh && HoseNozzleMesh->IsVisible())
	{
		return HoseNozzleMesh->GetComponentTransform().TransformPosition(FVector(32.0f, 0.0f, 0.0f));
	}
	return GetActorLocation() + GetActorForwardVector() * 48.0f + GetActorRightVector() * 18.0f + FVector(0.0f, 0.0f, bIsCrouchingLow ? 8.0f : 32.0f);
}

FVector AFirefighterCharacter::GetNozzleCouplingWorldLocation() const
{
	if (HoseNozzleMesh && HoseNozzleMesh->IsVisible())
	{
		return HoseNozzleMesh->GetComponentTransform().TransformPosition(FVector(-18.0f, 0.0f, 0.0f));
	}
	return GetActorLocation() + FVector(0.0f, 0.0f, 18.0f);
}

void AFirefighterCharacter::HidePhysicalFireHose()
{
	bIsHoseKinked = false;
	CurrentHosePathLengthCm = 0.0f;
	HoseCornerAnchors.Empty();

	if (HoseNozzleMesh)
	{
		HoseNozzleMesh->SetVisibility(false);
	}
	for (USplineMeshComponent* Seg : PhysicalHoseSegments)
	{
		if (Seg)
		{
			Seg->SetVisibility(false);
		}
	}
	if (EquippedExtinguisher)
	{
		EquippedExtinguisher->ExternalPressureMultiplier = 1.0f;
	}
}

void AFirefighterCharacter::UpdatePhysicalFireHose(float DeltaTime)
{
	if (!ConnectedFireTruck || !GetWorld())
	{
		HidePhysicalFireHose();
		return;
	}

	if (KinkWarningCooldown > 0.0f)
	{
		KinkWarningCooldown = FMath::Max(0.0f, KinkWarningCooldown - DeltaTime);
	}

	// 1. 3D Pirinç/Alüminyum Lansı (Nozul) Karakterin Sağ Eline veya Yere Yerleştir
	if (HoseNozzleMesh)
	{
		if (bHasTruckHose && ActiveTool == EFirefighterTool::Extinguisher)
		{
			FVector AimDir = GetActorForwardVector();
			if (APlayerController* PC = Cast<APlayerController>(GetController()))
			{
				FVector CamLoc;
				FRotator CamRot;
				PC->GetPlayerViewPoint(CamLoc, CamRot);
				AimDir = CamRot.Vector().GetSafeNormal();
			}
			const FVector HandOrigin = GetActorLocation()
				+ GetActorForwardVector() * 34.0f
				+ GetActorRightVector() * 20.0f
				+ FVector(0.0f, 0.0f, bIsCrouchingLow ? 6.0f : 28.0f);
			HoseNozzleMesh->SetWorldLocation(HandOrigin);
			HoseNozzleMesh->SetWorldRotation(AimDir.Rotation());
			HoseNozzleMesh->SetWorldScale3D(FVector(0.95f));
			HoseNozzleMesh->SetVisibility(true);
		}
		else if (bHoseDroppedOnGround)
		{
			HoseNozzleMesh->SetWorldLocation(DroppedHoseLocation + FVector(0.0f, 0.0f, 4.0f));
			HoseNozzleMesh->SetWorldRotation(FRotator(0.0f, GetActorRotation().Yaw, 0.0f));
			HoseNozzleMesh->SetWorldScale3D(FVector(1.05f));
			HoseNozzleMesh->SetVisibility(true);
		}
		else
		{
			HoseNozzleMesh->SetVisibility(false);
		}
	}

	// 2. İtfaiye Aracı Arka Makarası -> Köşe Sarma Düğümleri -> Lans Bağlantısı
	const FVector TruckReelPos = ConnectedFireTruck->GetActorLocation() + ConnectedFireTruck->GetActorRotation().RotateVector(FVector(-280.0f, 0.0f, 52.0f));
	const FVector EndPos = bHasTruckHose ? GetNozzleCouplingWorldLocation() : (DroppedHoseLocation + FVector(0.0f, 0.0f, 4.0f));

	FCollisionQueryParams WallQuery(SCENE_QUERY_STAT(FireHoseWrap), true);
	WallQuery.AddIgnoredActor(this);
	WallQuery.AddIgnoredActor(ConnectedFireTruck);
	if (EquippedExtinguisher)
	{
		WallQuery.AddIgnoredActor(EquippedExtinguisher);
	}
	for (TActorIterator<AFireActor> FireIt(GetWorld()); FireIt; ++FireIt)
	{
		WallQuery.AddIgnoredActor(*FireIt);
	}

	// Son düğümden (veya makaradan) lansa görüş hattı duvar/kapı kasası ile kesiliyorsa köşe düğümü ekle
	const FVector LastAnchor = (HoseCornerAnchors.Num() > 0) ? HoseCornerAnchors.Last() : TruckReelPos;
	FHitResult WrapHit;
	const FVector TraceFrom = LastAnchor + FVector(0.0f, 0.0f, 18.0f);
	const FVector TraceTo = EndPos + FVector(0.0f, 0.0f, 12.0f);
	if (FVector::Dist(TraceFrom, TraceTo) > 120.0f &&
		GetWorld()->LineTraceSingleByChannel(WrapHit, TraceFrom, TraceTo, ECC_WorldStatic, WallQuery))
	{
		const FVector NewCorner = WrapHit.ImpactPoint + WrapHit.ImpactNormal * 24.0f;
		if (HoseCornerAnchors.Num() < 8 && FVector::Dist2D(NewCorner, LastAnchor) > 85.0f && FVector::Dist2D(NewCorner, EndPos) > 75.0f)
		{
			HoseCornerAnchors.Add(NewCorner);
		}
	}
	else if (HoseCornerAnchors.Num() > 0)
	{
		// Geri dönüldüğünde bir önceki düğümden lansa engel kalmadıysa son köşe düğümünü çöz
		const FVector PrevAnchor = (HoseCornerAnchors.Num() >= 2) ? HoseCornerAnchors[HoseCornerAnchors.Num() - 2] : TruckReelPos;
		FHitResult ClearHit;
		if (!GetWorld()->LineTraceSingleByChannel(ClearHit, PrevAnchor + FVector(0.0f, 0.0f, 18.0f), TraceTo, ECC_WorldStatic, WallQuery))
		{
			HoseCornerAnchors.Pop();
		}
	}

	// Tüm kontrol noktalarını birleştir: [TruckReelPos, ...HoseCornerAnchors, EndPos]
	TArray<FVector> ControlNodes;
	ControlNodes.Reserve(HoseCornerAnchors.Num() + 2);
	ControlNodes.Add(TruckReelPos);
	for (const FVector& C : HoseCornerAnchors)
	{
		ControlNodes.Add(C);
	}
	ControlNodes.Add(EndPos);

	// 3. Toplam Yol Uzunluğu & Bükülme/Kıvrılma (Kink) Kontrolü
	float TotalPathLen = 0.0f;
	bIsHoseKinked = false;
	for (int32 i = 0; i + 1 < ControlNodes.Num(); ++i)
	{
		TotalPathLen += FVector::Dist(ControlNodes[i], ControlNodes[i + 1]);
	}
	for (int32 i = 1; i + 1 < ControlNodes.Num(); ++i)
	{
		const FVector InDir = (ControlNodes[i] - ControlNodes[i - 1]).GetSafeNormal2D();
		const FVector OutDir = (ControlNodes[i + 1] - ControlNodes[i]).GetSafeNormal2D();
		// Keskin geri dönüş (dot < -0.58 => ~125° dönüş / 55° iç açı) hortumu sıkar!
		if (FVector::DotProduct(InDir, OutDir) < -0.58f)
		{
			bIsHoseKinked = true;
			break;
		}
	}
	CurrentHosePathLengthCm = TotalPathLen;

	if (EquippedExtinguisher)
	{
		EquippedExtinguisher->ExternalPressureMultiplier = bIsHoseKinked ? 0.58f : 1.0f;
	}
	if (bIsHoseKinked && bIsSprayingExtinguisher && KinkWarningCooldown <= 0.0f)
	{
		KinkWarningCooldown = 3.5f;
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(6, 2.5f, FColor::Orange,
				TEXT("⚠️ [HORTUM KIVRILDI!] Keskin köşe basıncı düşürüyor — açınızı düzeltin!"));
		}
	}

	// Maksimum hortum uzunluğu kısıtı
	if (bHasTruckHose && TotalPathLen > MaxHoseLengthCm)
	{
		const FVector PullTarget = (ControlNodes.Num() >= 2) ? ControlNodes[ControlNodes.Num() - 2] : TruckReelPos;
		const FVector PullBackDir = (PullTarget - EndPos).GetSafeNormal2D();
		AddActorWorldOffset(PullBackDir * (TotalPathLen - MaxHoseLengthCm + 12.0f), true);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(6, 1.2f, FColor::Red,
				FString::Printf(TEXT("⚠️ [HORTUM MAKSİMUM UZUNLUK: %.0fm] İtfaiye aracını olay yerine daha yakın park edin!"), MaxHoseLengthCm * 0.01f));
		}
	}

	// 4. Yol Boyunca 17 Düzgün Örnek Nokta Çıkar & Zemin Teması (Ground Conform) Uygula
	const int32 NumPts = PhysicalHoseSegments.Num() + 1;
	TArray<FVector> SampledPts;
	SampledPts.Reserve(NumPts);

	for (int32 p = 0; p < NumPts; ++p)
	{
		const float DistAlong = (TotalPathLen > 1.0f)
			? (TotalPathLen * (static_cast<float>(p) / static_cast<float>(NumPts - 1)))
			: 0.0f;

		FVector Pt = TruckReelPos;
		float Accum = 0.0f;
		for (int32 i = 0; i + 1 < ControlNodes.Num(); ++i)
		{
			const float SegL = FVector::Dist(ControlNodes[i], ControlNodes[i + 1]);
			if (Accum + SegL >= DistAlong || i + 2 == ControlNodes.Num())
			{
				const float LocalAlpha = (SegL > 1.0f) ? FMath::Clamp((DistAlong - Accum) / SegL, 0.0f, 1.0f) : 0.0f;
				Pt = FMath::Lerp(ControlNodes[i], ControlNodes[i + 1], LocalAlpha);
				break;
			}
			Accum += SegL;
		}

		// Ara noktaları gerçek zemine oturt (ilk ve son uçlar makaradan/elden yumuşak iner)
		const float U = static_cast<float>(p) / static_cast<float>(NumPts - 1);
		if (p > 0 && p < NumPts - 1)
		{
			FHitResult GroundHit;
			const FVector GStart = Pt + FVector(0.0f, 0.0f, 95.0f);
			const FVector GEnd = Pt - FVector(0.0f, 0.0f, 260.0f);
			if (GetWorld()->LineTraceSingleByChannel(GroundHit, GStart, GEnd, ECC_WorldStatic, WallQuery))
			{
				const float FloorZ = GroundHit.ImpactPoint.Z + 4.8f;
				// Makaradan ve elden yumuşak iniş/çıkış eğrisi
				const float EndBlend = FMath::Clamp(FMath::Min(U, 1.0f - U) * 4.5f, 0.0f, 1.0f);
				Pt.Z = FMath::Lerp(Pt.Z, FloorZ, EndBlend);
			}
		}

		SampledPts.Add(Pt);
	}

	// 5. Basınç Şişmesi (Swell) & Islaklık + 3D SplineMesh Segmentlerini Güncelle
	const float RadiusScale = bIsSprayingExtinguisher ? 1.15f : (bHoseValveOpen ? 1.04f : 0.88f);
	if (HoseCanvasDynMat)
	{
		HoseCanvasDynMat->SetScalarParameterValue(TEXT("Wetness"), bIsSprayingExtinguisher ? 0.65f : 0.25f);
	}

	for (int32 i = 0; i < PhysicalHoseSegments.Num(); ++i)
	{
		USplineMeshComponent* Seg = PhysicalHoseSegments[i];
		if (!Seg)
		{
			continue;
		}
		if (i + 1 >= SampledPts.Num())
		{
			Seg->SetVisibility(false);
			continue;
		}

		const FVector P0 = SampledPts[i];
		const FVector P1 = SampledPts[i + 1];
		const FVector SegVec = P1 - P0;
		if (SegVec.SizeSquared() < 4.0f)
		{
			Seg->SetVisibility(false);
			continue;
		}

		const FVector Tan0 = (i > 0) ? ((P1 - SampledPts[i - 1]) * 0.5f) : SegVec;
		const FVector Tan1 = (i + 2 < SampledPts.Num()) ? ((SampledPts[i + 2] - P0) * 0.5f) : SegVec;

		Seg->SetWorldLocation(FVector::ZeroVector);
		Seg->SetWorldRotation(FRotator::ZeroRotator);
		Seg->SetWorldScale3D(FVector::OneVector);
		Seg->SetStartScale(FVector2D(RadiusScale, RadiusScale), false);
		Seg->SetEndScale(FVector2D(RadiusScale, RadiusScale), false);
		Seg->SetStartAndEnd(P0, Tan0, P1, Tan1, false);
		Seg->UpdateMesh();
		Seg->SetVisibility(true);
	}
}

void AFirefighterCharacter::ToggleNozzleSprayPattern()
{
	if (!EquippedExtinguisher || !bHasTruckHose)
	{
		return;
	}

	const ENozzleSprayPattern NewPattern = EquippedExtinguisher->ToggleSprayPattern();
	const bool bIsFog = (NewPattern == ENozzleSprayPattern::FogCone);

	if (USoundWave* ClickSnd = UFireAudioHelper::GetRadioStaticSound())
	{
		UGameplayStatics::PlaySound2D(this, ClickSnd, 0.28f * UFireAudioHelper::GetEffectiveVolume(), bIsFog ? 1.25f : 1.55f);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(9, 2.8f, bIsFog ? FColor::Cyan : FColor::White,
			bIsFog
				? TEXT("🌫️ [NOZUL: GENİŞ SİS PERDESİ (FOG)] %65 Isı Kalkanı + Sıcak Kapı/Gaz Soğutma Aktif!")
				: TEXT("💧 [NOZUL: DÜZ TAZYİK (JET)] Maksimum Menzil & Derin Söndürme Aktif!"));
	}
}

void AFirefighterCharacter::UpdateLookedAtDoorCheck(float DeltaTime)
{
	if (DoorHeatCheckTimer > 0.0f)
	{
		DoorHeatCheckTimer = FMath::Max(0.0f, DoorHeatCheckTimer - DeltaTime);
	}

	bIsLookingAtClosedDoor = false;
	LookedAtDoorActor.Reset();

	if (!GetWorld() || bIsSleepingInBed)
	{
		return;
	}

	FVector ViewLoc;
	FRotator ViewRot;
	if (AController* Ctrl = GetController())
	{
		Ctrl->GetPlayerViewPoint(ViewLoc, ViewRot);
	}
	else
	{
		return;
	}

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (EquippedExtinguisher) Params.AddIgnoredActor(EquippedExtinguisher);

	if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLoc, ViewLoc + ViewRot.Vector() * 270.0f, ECC_Visibility, Params))
	{
		if (AActor* HitAct = Hit.GetActor())
		{
			if (!HitAct->IsHidden())
			{
				if (ABreachDoorActor* BreachDoor = Cast<ABreachDoorActor>(HitAct))
				{
					if (!BreachDoor->bIsBreached)
					{
						bIsLookingAtClosedDoor = true;
						LookedAtDoorActor = HitAct;
					}
				}
				else
				{
#if WITH_EDITOR
					const FString Lbl = HitAct->GetActorLabel();
#else
					const FString Lbl = HitAct->GetName();
#endif
					if (Lbl.Contains(TEXT("Door"), ESearchCase::IgnoreCase) && !Lbl.Contains(TEXT("Doorway"), ESearchCase::IgnoreCase))
					{
						bIsLookingAtClosedDoor = true;
						LookedAtDoorActor = HitAct;
					}
				}
			}
		}
	}
}

void AFirefighterCharacter::PerformDoorHeatCheck()
{
	if (!GetWorld())
	{
		return;
	}

	AActor* Door = LookedAtDoorActor.Get();
	if (!Door)
	{
		// Önce yakındaki kilitli ABreachDoorActor'ı kontrol et
		for (TActorIterator<ABreachDoorActor> DoorIt(GetWorld()); DoorIt; ++DoorIt)
		{
			if (!DoorIt->bIsBreached && FVector::Dist2D(DoorIt->GetDoorCenterWorldLocation(), GetActorLocation()) <= DoorIt->InteractionRadiusCm)
			{
				Door = *DoorIt;
				break;
			}
		}
	}
	if (!Door)
	{
		// Yakında (200 cm) kapalı başka bir kapı varsa onu da bul
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			AActor* Cand = *It;
			if (!Cand || Cand->IsHidden()) continue;
#if WITH_EDITOR
			const FString Lbl = Cand->GetActorLabel();
#else
			const FString Lbl = Cand->GetName();
#endif
			if (Lbl.Contains(TEXT("Door"), ESearchCase::IgnoreCase) && !Lbl.Contains(TEXT("Doorway"), ESearchCase::IgnoreCase) &&
				FVector::Dist(Cand->GetActorLocation(), GetActorLocation()) < 220.0f)
			{
				Door = Cand;
				break;
			}
		}
	}

	if (!Door)
	{
		return;
	}

	ABreachDoorActor* BreachDoor = Cast<ABreachDoorActor>(Door);
	if (BreachDoor)
	{
		BreachDoor->MarkHeatChecked();
	}

	// Kapı arkasındaki en yakın aktif yangınların sıcaklığını ve Backdraft riskini hesapla
	float DoorSurfaceTempC = 24.0f;
	bool bBackdraftRisk = false;
	for (TActorIterator<AFireActor> FireIt(GetWorld()); FireIt; ++FireIt)
	{
		if (FireIt->IsExtinguished()) continue;
		const float Dist = FVector::Dist(FireIt->GetActorLocation(), Door->GetActorLocation());
		if (Dist < 650.0f)
		{
			const float Prox = FMath::Clamp(1.0f - (Dist / 650.0f), 0.1f, 1.0f);
			const float HeatContrib = FireIt->TemperatureCelsius * 0.36f * Prox;
			DoorSurfaceTempC = FMath::Max(DoorSurfaceTempC, 24.0f + HeatContrib);
			if (FireIt->HasBackdraftRisk())
			{
				bBackdraftRisk = true;
			}
		}
	}

	// Eğer sıradan bir iç kapı soğuksa ve oyuncu zaten kontrol edip tekrar [T] bastıysa kapıyı güvenle aç!
	// Kilitli ABreachDoorActor ise daima [E] basılı tutarak veya [2] Balta ile zorlanarak açılır.
	if (!BreachDoor && DoorSurfaceTempC < 48.0f && !bBackdraftRisk && LastCheckedCoolDoor.Get() == Door)
	{
		Door->SetActorEnableCollision(false);
		Door->SetActorHiddenInGame(true);
		LastCheckedCoolDoor.Reset();
		DoorHeatCheckMessage = TEXT("🚪 KAPI GÜVENLE AÇILDI — Arkada aktif alev/basınç yok.");
		DoorHeatCheckColor = FLinearColor(0.22f, 0.95f, 0.45f, 1.0f);
		DoorHeatCheckTimer = 3.2f;
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), Door->GetActorLocation(), 0.45f, 1.35f);
		return;
	}

	DoorHeatCheckTimer = 5.0f;
	if (bBackdraftRisk || DoorSurfaceTempC >= 115.0f)
	{
		LastCheckedCoolDoor.Reset();
		DoorHeatCheckMessage = FString::Printf(
			TEXT("🔥 KAPI YANIYOR (%.0f°C) — BACKDRAFT RİSKİ! Kırmadan önce [X] SİS PERDESİ ile soğut!"),
			DoorSurfaceTempC);
		DoorHeatCheckColor = FLinearColor(1.0f, 0.22f, 0.08f, 1.0f);
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetFireSizzleSound(), Door->GetActorLocation(), 0.95f, 1.1f);
	}
	else if (DoorSurfaceTempC >= 48.0f)
	{
		LastCheckedCoolDoor.Reset();
		DoorHeatCheckMessage = FString::Printf(
			TEXT("⚠️ KAPI SICAK (%.0f°C) — İçeride yangın var! Hortum hazır olmalı."),
			DoorSurfaceTempC);
		DoorHeatCheckColor = FLinearColor(1.0f, 0.68f, 0.14f, 1.0f);
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), Door->GetActorLocation(), 0.35f, 1.4f);
	}
	else
	{
		LastCheckedCoolDoor = Door;
		DoorHeatCheckMessage = BreachDoor
			? FString::Printf(TEXT("✋ KAPI SICAKLIĞI NORMAL (%.0f°C) — Kilitli/Sıkışmış! [E] BASILI TUTARAK zorla veya [2] Balta ile kır!"), DoorSurfaceTempC)
			: FString::Printf(TEXT("✋ KAPI SOĞUK (%.0f°C) — Güvenli! Açmak için tekrar [T] veya [2] Balta kullanın."), DoorSurfaceTempC);
		DoorHeatCheckColor = FLinearColor(0.25f, 0.92f, 0.45f, 1.0f);
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), Door->GetActorLocation(), 0.28f, 1.55f);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(67, 5.0f, DoorHeatCheckColor.ToFColor(true), DoorHeatCheckMessage);
	}
}



