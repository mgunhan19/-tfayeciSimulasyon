// Copyright Epic Games, Inc. All Rights Reserved.

#include "FirefighterCharacter.h"
#include "SceneNames.h"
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
#include "Scenarios/TrappedVehicleActor.h"
#include "Scenarios/RescueCatActor.h"
#include "Scenarios/TelescopicLadderActor.h"
#include "FireHintSubsystem.h"
#include "VictimAnimInstance.h"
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
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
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

	// Doğum noktası doluysa oyun karaktersiz başlamasın; BeginPlay karakteri zaten yatağa taşır
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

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
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(TEXT("/Game/FireSimulation/Karakter/SK_Itfaiyeci.SK_Itfaiyeci"));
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
	InitializeAxeMesh();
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
		// Gerçek insan modeli; bulunamazsa eski manken kullanılır
		USkeletalMesh* CharacterMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/FireSimulation/Karakter/SK_Itfaiyeci.SK_Itfaiyeci"));
		if (!CharacterMesh && MeshComp->GetSkeletalMeshAsset() == nullptr)
		{
			CharacterMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
		}
		if (CharacterMesh && MeshComp->GetSkeletalMeshAsset() != CharacterMesh)
		{
			MeshComp->EmptyOverrideMaterials();
			MeshComp->SetSkeletalMeshAsset(CharacterMesh);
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
				const FString Label = SceneNames::Get(A);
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
			const FString Lbl = SceneNames::Get(*It);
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
					// Yalnızca eski, dev ölçekli yatak modeli küçültülür
					const UStaticMesh* BedModel = BedSMA->GetStaticMeshComponent() ? BedSMA->GetStaticMeshComponent()->GetStaticMesh() : nullptr;
					if (BedModel && BedModel->GetName().Contains(TEXT("bedSingle")) && BedSMA->GetActorScale3D().GetMax() > 0.45f)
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
				BedQ.bTraceComplex = true; // Basit çarpışma kutusu başlık yüksekliğine kadar çıkar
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
					const FString PLbl = SceneNames::Get(*PropIt);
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

			// Yastık varsa baş oraya gelir; yoksa yatak modelinin baş ucu kullanılır
			FVector HeadDirection(-1.0f, 0.0f, 0.0f);
			if (FoundBedActor)
			{
				// SM_Bed modelinin başlığı -X, eski yatağınki +Y yönündedir
				const AStaticMeshActor* BedMeshActor = Cast<AStaticMeshActor>(FoundBedActor);
				const UStaticMesh* BedModel = (BedMeshActor && BedMeshActor->GetStaticMeshComponent()) ? BedMeshActor->GetStaticMeshComponent()->GetStaticMesh() : nullptr;
				const FVector LocalHead = (BedModel && BedModel->GetName().Contains(TEXT("SM_Bed"))) ? FVector(-1.0f, 0.0f, 0.0f) : FVector(0.0f, 1.0f, 0.0f);
				HeadDirection = FoundBedActor->GetActorRotation().RotateVector(LocalHead).GetSafeNormal2D();
			}
			TArray<AActor*> BedActors;
			if (FoundBedActor)
			{
				BedActors.Add(FoundBedActor);
			}
			for (TActorIterator<AStaticMeshActor> PartIt(GetWorld()); PartIt; ++PartIt)
			{
				const FString PartLabel = SceneNames::Get(*PartIt);
				if (!PartLabel.Contains(TEXT("Station_Bed1_"), ESearchCase::IgnoreCase)
					|| FVector::Dist2D(PartIt->GetActorLocation(), BedOrigin) > 250.0f)
				{
					continue;
				}
				BedActors.Add(*PartIt);
				if (PartLabel.Contains(TEXT("Pillow"), ESearchCase::IgnoreCase))
				{
					FVector PillowOrigin, PillowExtent;
					PartIt->GetActorBounds(false, PillowOrigin, PillowExtent);
					const FVector ToPillow = PillowOrigin - BedOrigin;
					HeadDirection = (BedExtent.X >= BedExtent.Y)
						? FVector(FMath::Sign(ToPillow.X), 0.0f, 0.0f)
						: FVector(0.0f, FMath::Sign(ToPillow.Y), 0.0f);
				}
				else if (PartLabel.Contains(TEXT("Cover"), ESearchCase::IgnoreCase))
				{
					// Gövde yorganın içine gömülmesin, üstüne uzansın
					FVector CoverOrigin, CoverExtent;
					PartIt->GetActorBounds(false, CoverOrigin, CoverExtent);
					MattressTopZ = FMath::Max(MattressTopZ, CoverOrigin.Z + CoverExtent.Z);
				}
			}
			if (HeadDirection.IsNearlyZero())
			{
				HeadDirection = FVector(-1.0f, 0.0f, 0.0f);
			}
			BeginSleepInBed(BedOrigin, HeadDirection, FMath::Max(BedExtent.X, BedExtent.Y) * 2.0f, MattressTopZ, BedBottomZ, DirToPole, BedActors);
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
	// Eğitim sahası bilerek gündüzdür: orada güneş kısılmaz
	if (GetWorld() && !GetWorld()->GetMapName().Contains(TEXT("Lvl_Egitim")))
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
	UpdateActionAnimations(DeltaTime);
	UpdateBedAnimation(DeltaTime);
	UpdatePoseGait();
	UpdateHoseHoldAnimation(DeltaTime);
	UpdateCameraView(DeltaTime);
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

		// Giyinme, tekme, kaldırma gibi hareketler bitene kadar yürüme ve el işleri kilitli
		const bool bActionLocked = IsActionLocked();
		if (!bActionLocked && (ForwardInput != 0.0f || RightInput != 0.0f))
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
		if (!bActionLocked && PC->WasInputKeyJustPressed(EKeys::SpaceBar))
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
			if (PC->IsInputKeyDown(EKeys::LeftMouseButton) && !bActionLocked)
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
					bool bUsingLadder = false;
					if (GetWorld())
					{
						for (TActorIterator<ATelescopicLadderActor> LadderIt(GetWorld()); LadderIt; ++LadderIt)
						{
							if (LadderIt->LadderState == ELadderState::Climbing ||
								(LadderIt->LadderState == ELadderState::PlacedReady && FVector::Dist2D(GetActorLocation(), LadderIt->GetActorLocation()) < 340.0f))
							{
								bUsingLadder = true;
								break;
							}
						}
					}
					if (!bUsingLadder)
					{
						ToggleFlashlight();
					}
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
		if (!bIsSleepingInBed && !bActionLocked && PC->WasInputKeyJustPressed(EKeys::T))
		{
			PerformDoorHeatCheck();
		}

		// 5b4. C Tuşu (yaya iken): Eldivenle SCBA kask vizöründeki buğu ve isi temizle!
		if (!bIsSleepingInBed && !bActionLocked && PC->WasInputKeyJustPressed(EKeys::C))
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

		// 5e. V Tuşu: İtfaiye aracına bin
		if (!bActionLocked && PC->WasInputKeyJustPressed(EKeys::V))
		{
			TryEnterFireTruck();
			if (!GetController())
			{
				return; // Kontrol araca geçti
			}
		}

		// 6. E Tuşu: Kurtarma / Ekipman Alma (Araca binmez, borudan kaymaz)
		if (!bActionLocked && PC->WasInputKeyJustPressed(EKeys::E))
		{
			InteractWithNearbyExtinguisher();
		}

		// 7. R Tuşu: Hortumu İtfaiye Aracından Çek / İkinci R ile Olduğu Yere Bırak / Yerdeki Hortumu Tekrar Al!
		if (!bActionLocked && !GetPoseAnim() && PC->WasInputKeyJustPressed(EKeys::R))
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
	bHoseLastClearValid = false;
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
					UFireHintSubsystem::Show(this, 6, 3.0f, FColor::Yellow,
						bHoseDroppedOnGround
							? TEXT("🚒 Yere bıraktığınız hortum ucuna (veya İtfaiye Aracına) yaklaşıp [R] tuşuna basın!")
							: TEXT("🚒 Hortumu çekmek için İtfaiye Aracına yaklaşın ve [R] tuşuna basın!"));
				}
			}
		}

		// 8. Ses Kontrolü: [-] / PageDown ile Sesi Azalt, [+] / PageUp ile Sesi Artır, M ile Sustur
		if (PC->WasInputKeyJustPressed(EKeys::Hyphen) || PC->WasInputKeyJustPressed(EKeys::Subtract) || PC->WasInputKeyJustPressed(EKeys::PageDown))
		{
			UFireAudioHelper::AdjustMasterVolume(-0.1f, GetWorld());
			if (GEngine)
			{
				const float Vol = UFireAudioHelper::GetMasterVolume() * 100.0f;
				UFireHintSubsystem::Show(this, 15, 1.8f, FColor::Cyan, FString::Printf(TEXT("🔉 [SES AZALTILDI] Seviye: %%%.0f"), Vol));
			}
		}
		if (PC->WasInputKeyJustPressed(EKeys::Equals) || PC->WasInputKeyJustPressed(EKeys::Add) || PC->WasInputKeyJustPressed(EKeys::PageUp))
		{
			UFireAudioHelper::AdjustMasterVolume(+0.1f, GetWorld());
			if (GEngine)
			{
				const float Vol = UFireAudioHelper::GetMasterVolume() * 100.0f;
				UFireHintSubsystem::Show(this, 15, 1.8f, FColor::Cyan, FString::Printf(TEXT("🔊 [SES ARTIRILDI] Seviye: %%%.0f"), Vol));
			}
		}
		if (PC->WasInputKeyJustPressed(EKeys::M))
		{
			UFireAudioHelper::ToggleMute(GetWorld());
			if (GEngine)
			{
				const bool bMuted = UFireAudioHelper::IsMuted();
				UFireHintSubsystem::Show(this, 15, 2.0f, bMuted ? FColor::Red : FColor::Green,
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
			UFireHintSubsystem::Show(this, 6, 2.5f, FColor::Yellow,
				TEXT("🚒 [HORTUM GEREKLİ] İtfaiye aracının yanına gidip [R] tuşuyla yüksek basınçlı yangın hortumunu çekin!"));
		}
		return;
	}
	if (!bHoseValveOpen)
	{
		if (GEngine)
		{
			UFireHintSubsystem::Show(this, 6, 2.0f, FColor::Orange,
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
	}
}

void AFirefighterCharacter::InteractWithNearbyExtinguisher()
{
	// 1. Zaten bir kazazede taşınıyorsa, E tuşu ile yere bırakılabilir
	if (AssistedVictim)
	{
		AssistedVictim->StopAssisting();
		AssistedVictim = nullptr;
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

	for (TActorIterator<ATrappedVehicleActor> TrappedIt(GetWorld()); TrappedIt; ++TrappedIt)
	{
		if (!TrappedIt->bDoorCutOpen && FVector::Dist2D(GetActorLocation(), TrappedIt->GetActorLocation()) < 340.0f)
		{
			return;
		}
	}

	for (TActorIterator<ARescueCatActor> CatIt(GetWorld()); CatIt; ++CatIt)
	{
		if ((CatIt->CatState == ECatRescueState::ScaredOnBranch || CatIt->CatState == ECatRescueState::CalmedReady) &&
			FVector::Dist(GetActorLocation(), CatIt->GetActorLocation()) < 320.0f)
		{
			return;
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
			if (Victim && !Victim->bIsRescued && !Victim->bIsBeingAssisted && !Victim->IsBeingLaidDown())
			{
				Victim->StartAssisting(this);
				AssistedVictim = Victim->bIsBeingAssisted ? Victim : nullptr;
				return;
			}
		}
	}

	if (bHit)
	{
		// 7. Yakındaki başka yangın söndürücüyü kuşan
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AFireExtinguisher* FoundExtinguisher = Cast<AFireExtinguisher>(Overlap.GetActor());
			if (FoundExtinguisher && FoundExtinguisher != EquippedExtinguisher)
			{
				EquipExtinguisher(FoundExtinguisher);
				return;
			}
		}
	}
}

namespace
{
	void SetBodyMaterial(USkeletalMeshComponent* Body, FName Slot, const TCHAR* Path)
	{
		const int32 Index = Body ? Body->GetMaterialIndex(Slot) : INDEX_NONE;
		UMaterialInterface* Mat = Index != INDEX_NONE ? LoadObject<UMaterialInterface>(nullptr, Path) : nullptr;
		if (Mat)
		{
			Body->SetMaterial(Index, Mat);
		}
	}

	void ShowBodySection(USkeletalMeshComponent* Body, FName Slot, bool bShow)
	{
		const int32 Index = Body ? Body->GetMaterialIndex(Slot) : INDEX_NONE;
		if (Index != INDEX_NONE)
		{
			for (int32 Lod = 0; Lod < Body->GetNumLODs(); ++Lod)
			{
				Body->ShowMaterialSection(Index, Index, bShow, Lod);
			}
		}
	}
}

void AFirefighterCharacter::ApplyFirefighterUniform()
{
	// Reflektörlü müdahale ceketi ve pantolonu
	SetBodyMaterial(GetMesh(), TEXT("Jacket1"), TEXT("/Game/FireSimulation/Karakter/MI_Mudahale_Ceket.MI_Mudahale_Ceket"));
	SetBodyMaterial(GetMesh(), TEXT("Jeans1"), TEXT("/Game/FireSimulation/Karakter/MI_Mudahale_Pantolon.MI_Mudahale_Pantolon"));
}

void AFirefighterCharacter::SetupFirefighterEquipment()
{
	USkeletalMeshComponent* CharacterMesh = GetMesh();
	USkeletalMesh* BodyAsset = CharacterMesh ? CharacterMesh->GetSkeletalMeshAsset() : nullptr;
	if (!BodyAsset)
	{
		return;
	}

	// Ekipman modelleri gövdenin ayakta duruş ölçülerine göre yapıldı; kemiğe göre konumları buradan hesaplanır
	const FReferenceSkeleton& RefSkeleton = BodyAsset->GetRefSkeleton();
	auto BoneInBodySpace = [&RefSkeleton](FName Bone)
	{
		FTransform Result = FTransform::Identity;
		for (int32 Index = RefSkeleton.FindBoneIndex(Bone); Index != INDEX_NONE; Index = RefSkeleton.GetParentIndex(Index))
		{
			Result = Result * RefSkeleton.GetRefBonePose()[Index];
		}
		return Result;
	};

	auto AttachPart = [&](const TCHAR* CompName, FName Bone, const TCHAR* MeshPath, const TCHAR* MatPath, const FTransform& InBodySpace, bool bIsHelmetPart)
	{
		UStaticMesh* PartMesh = LoadObject<UStaticMesh>(nullptr, MeshPath);
		if (!PartMesh || RefSkeleton.FindBoneIndex(Bone) == INDEX_NONE)
		{
			return;
		}
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, CompName);
		Comp->SetupAttachment(CharacterMesh, Bone);
		Comp->SetStaticMesh(PartMesh);
		Comp->SetRelativeTransform(InBodySpace.GetRelativeTransform(BoneInBodySpace(Bone)));
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UMaterialInterface* Mat = MatPath ? LoadObject<UMaterialInterface>(nullptr, MatPath) : nullptr)
		{
			Comp->SetMaterial(0, Mat);
		}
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

	AttachPart(TEXT("FF_Kask"), TEXT("head"), TEXT("/Game/Fab/Firefighter_Helmet/base.base"), TEXT("/Game/FireSimulation/Models/Kask/M_ItfaiyeKaski.M_ItfaiyeKaski"),
		FTransform(FQuat::Identity, FVector(0.0f, 1.5f, 167.5f), FVector(0.2f)), true);
	AttachPart(TEXT("FF_YuzMaskesi"), TEXT("head"), TEXT("/Game/FireSimulation/Karakter/SM_Yuz_Maskesi.SM_Yuz_Maskesi"), nullptr, FTransform::Identity, false);
	AttachPart(TEXT("FF_SolunumTupu"), TEXT("spine_04"), TEXT("/Game/FireSimulation/Karakter/SM_SCBA.SM_SCBA"), nullptr, FTransform::Identity, false);
}

void AFirefighterCharacter::ApplyStationDutyUniform()
{
	// Lacivert istasyon kıyafeti (reflektörlü müdahale kıyafeti henüz giyilmemiş)
	SetBodyMaterial(GetMesh(), TEXT("Jacket1"), TEXT("/Game/FireSimulation/Karakter/MI_Istasyon_Ceket.MI_Istasyon_Ceket"));
	SetBodyMaterial(GetMesh(), TEXT("Jeans1"), TEXT("/Game/FireSimulation/Karakter/MI_Istasyon_Pantolon.MI_Istasyon_Pantolon"));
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
	// Tüpün omuz askıları gövde modelinin parçasıdır; saç kaskın altında görünmez
	ShowBodySection(GetMesh(), TEXT("Backpack1"), bShowSCBA);
	ShowBodySection(GetMesh(), TEXT("Hair"), !bShowHelmet);
}

void AFirefighterCharacter::EquipTurnoutGearStage(int32 Stage)
{
	if (Stage >= 1)
	{
		// 1. Aşama: Reflektörlü yanmaz itfaiye tulumu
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
}

void AFirefighterCharacter::CycleHoseNozzleAgent()
{
	if (!EquippedExtinguisher || !bHasTruckHose)
	{
		return;
	}

	EquippedExtinguisher->CycleNozzleAgent();

	if (USoundWave* ClickSnd = UFireAudioHelper::GetRadioStaticSound())
	{
		UGameplayStatics::PlaySound2D(this, ClickSnd, 0.35f * UFireAudioHelper::GetEffectiveVolume(), 1.35f);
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

	if (GuidedCount == 0)
	{
		UFireHintSubsystem::Show(this, 84, 2.5f, FColor::Yellow,
			TEXT("📣 [YÖNLENDİRME SİNYALİ] Yakında yönlendirilecek orman hayvanı bulunamadı."));
	}
}

void AFirefighterCharacter::BeginSleepInBed(const FVector& BedCenter, const FVector& HeadDirection, float BedLength, float MattressTopZ,
	float FloorZ, const FVector& PreferredSide, const TArray<AActor*>& BedActors)
{
	// Animasyon ölçüleri: gövde, durma noktasının 87 cm arkasına yatar; baş kalçadan 75 cm ileridedir
	constexpr float LieBehind = 87.0f;
	constexpr float BedAnimHeight = 50.0f;
	const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 96.0f;
	const FVector HipPoint = BedCenter + HeadDirection * (BedLength * 0.5f - FMath::Min(119.0f, BedLength * 0.5f));

	// Yatağın iki yanından boş olanı seç; ikisi de boşsa direğe yakın olanı
	const FVector Perpendicular(-HeadDirection.Y, HeadDirection.X, 0.0f);
	FVector BestSide = Perpendicular;
	float BestScore = -1000.0f;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActors(BedActors);
	for (const float Sign : { 1.0f, -1.0f })
	{
		const FVector Side = Perpendicular * Sign;
		const FVector Stand(HipPoint.X + Side.X * (LieBehind + 22.0f), HipPoint.Y + Side.Y * (LieBehind + 22.0f), FloorZ + HalfHeight + 6.0f);
		float Score = static_cast<float>(FVector::DotProduct(Side, PreferredSide));
		if (GetWorld()->OverlapBlockingTestByChannel(Stand, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.0f, HalfHeight - 4.0f), Params))
		{
			Score -= 10.0f;
		}
		FHitResult Floor;
		if (!GetWorld()->LineTraceSingleByChannel(Floor, Stand, Stand - FVector(0.0f, 0.0f, HalfHeight + 40.0f), ECC_WorldStatic, Params))
		{
			Score -= 20.0f;
		}
		if (Score > BestScore)
		{
			BestScore = Score;
			BestSide = Side;
		}
	}

	// Ayakların basacağı zemini yatağın yanında ölç
	{
		const FVector Probe(HipPoint.X + BestSide.X * LieBehind, HipPoint.Y + BestSide.Y * LieBehind, FloorZ + 60.0f);
		FHitResult Floor;
		if (GetWorld()->LineTraceSingleByChannel(Floor, Probe, Probe - FVector(0.0f, 0.0f, 120.0f), ECC_WorldStatic, Params) && !Floor.bStartPenetrating)
		{
			FloorZ = Floor.ImpactPoint.Z;
		}
	}

	const FRotator Facing(0.0f, BestSide.Rotation().Yaw, 0.0f);
	BedStandLocation = FVector(HipPoint.X + BestSide.X * LieBehind, HipPoint.Y + BestSide.Y * LieBehind, FloorZ + HalfHeight + 2.0f);
	SavedBedWakeUpLocation = BedStandLocation + BestSide * 22.0f;
	SavedBedWakeUpRotation = Facing;
	BedMeshLift = FMath::Clamp((MattressTopZ - FloorZ) - BedAnimHeight, -25.0f, 40.0f);

	bIsSleepingInBed = true;
	bGettingOutOfBed = false;
	SetActorLocationAndRotation(BedStandLocation, Facing, false, nullptr, ETeleportType::TeleportPhysics);
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->DisableMovement();
		GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}

	// Ayak IK'sı yatarken ayakları zemine çekmesin diye yatakta sade animasyon oynatıcı kullanılır
	const bool bHeadOnLeft = FVector::DotProduct(HeadDirection, -Facing.RotateVector(FVector(0.0f, 1.0f, 0.0f))) > 0.0f;
	UAnimSequence* Sleep = LoadObject<UAnimSequence>(nullptr, bHeadOnLeft
		? TEXT("/Game/FireSimulation/Animations/AS_YatakUyku_Sol.AS_YatakUyku_Sol")
		: TEXT("/Game/FireSimulation/Animations/AS_YatakUyku_Sag.AS_YatakUyku_Sag"));
	BedGetUpSequence = LoadObject<UAnimSequence>(nullptr, bHeadOnLeft
		? TEXT("/Game/FireSimulation/Animations/AS_YatakKalkis_Sol.AS_YatakKalkis_Sol")
		: TEXT("/Game/FireSimulation/Animations/AS_YatakKalkis_Sag.AS_YatakKalkis_Sag"));
	if (USkeletalMeshComponent* Body = GetMesh())
	{
		SavedAnimClass = Body->GetAnimClass();
		Body->SetAnimInstanceClass(UVictimAnimInstance::StaticClass());
		if (UVictimAnimInstance* BedAnim = Cast<UVictimAnimInstance>(Body->GetAnimInstance()))
		{
			BedAnim->PlayPose(Sleep, 0.0f, true, 1.0f, 0.0f);
		}
		Body->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f + BedMeshLift));
		Body->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	}

	// Kamera ayak ucundan, yatan gövdeye bakar
	BedCameraOffset = -BestSide * LieBehind + HeadDirection * 15.0f + FVector(0.0f, 0.0f, MattressTopZ - BedStandLocation.Z + 25.0f);
	if (USpringArmComponent* Boom = GetCameraBoom())
	{
		Boom->TargetArmLength = 235.0f;
		Boom->SocketOffset = FVector::ZeroVector;
		Boom->TargetOffset = BedCameraOffset;
	}
	if (AController* Ctrl = GetController())
	{
		const FVector Look = (HeadDirection * 0.75f - BestSide * 0.65f).GetSafeNormal2D();
		BedViewRotation = FRotator(-32.0f, Look.Rotation().Yaw, 0.0f);
		BedViewLockTimer = 2.0f;
		Ctrl->SetControlRotation(BedViewRotation);
	}
}

void AFirefighterCharacter::UpdateBedAnimation(float DeltaTime)
{
	if (BedViewLockTimer > 0.0f)
	{
		BedViewLockTimer -= FMath::Min(DeltaTime, 0.1f);
		if (AController* Ctrl = GetController())
		{
			Ctrl->SetControlRotation(BedViewRotation);
		}
	}

	if (!bGettingOutOfBed)
	{
		return;
	}

	BedElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(BedElapsed / FMath::Max(0.1f, BedDuration), 0.0f, 1.0f);

	// Oturma ve kalkma sırasında yatak yüksekliği farkı kapanır, ayaklar zemine tam basar
	const float LiftAlpha = 1.0f - FMath::SmoothStep(0.33f, 0.80f, Alpha);
	// Ayağa kalkarken yataktan yarım adım uzaklaşır
	const float StepAlpha = FMath::SmoothStep(0.74f, 0.98f, Alpha);
	SetActorLocation(FMath::Lerp(BedStandLocation, SavedBedWakeUpLocation, StepAlpha), false, nullptr, ETeleportType::TeleportPhysics);
	if (USkeletalMeshComponent* Body = GetMesh())
	{
		Body->SetRelativeLocation(FVector(0.0f, 0.0f, FMath::Lerp(-98.0f, -96.0f + BedMeshLift, LiftAlpha)));
	}

	const float CameraAlpha = FMath::SmoothStep(0.25f, 0.95f, Alpha);
	if (USpringArmComponent* Boom = GetCameraBoom())
	{
		Boom->TargetArmLength = FMath::Lerp(235.0f, 260.0f, CameraAlpha);
		Boom->SocketOffset = FMath::Lerp(FVector::ZeroVector, FVector(0.0f, 45.0f, 45.0f), CameraAlpha);
		Boom->TargetOffset = FMath::Lerp(BedCameraOffset, FVector::ZeroVector, CameraAlpha);
	}

	if (Alpha >= 1.0f)
	{
		bGettingOutOfBed = false;
		if (USkeletalMeshComponent* Body = GetMesh())
		{
			Body->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
			Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			Body->SetAnimInstanceClass(SavedAnimClass);
		}
		if (GetCharacterMovement())
		{
			GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			GetCharacterMovement()->Velocity = FVector::ZeroVector;
		}
	}
}

UVictimAnimInstance* AFirefighterCharacter::GetPoseAnim() const
{
	return (PoseReasons.Num() > 0 && GetMesh()) ? Cast<UVictimAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr;
}

UVictimAnimInstance* AFirefighterCharacter::SetPoseOverride(FName Reason, bool bEnable)
{
	USkeletalMeshComponent* Body = GetMesh();
	if (!Body)
	{
		return nullptr;
	}
	if (bEnable)
	{
		if (PoseReasons.Num() == 0)
		{
			PoseSavedAnimClass = Body->GetAnimClass();
			Body->SetAnimInstanceClass(UVictimAnimInstance::StaticClass());
			PoseGait = -1;
		}
		PoseReasons.Add(Reason);
		UpdatePoseGait();
	}
	else if (PoseReasons.Remove(Reason) > 0 && PoseReasons.Num() == 0 && PoseSavedAnimClass)
	{
		Body->SetAnimInstanceClass(PoseSavedAnimClass);
	}
	return GetPoseAnim();
}

void AFirefighterCharacter::UpdatePoseGait()
{
	UVictimAnimInstance* Anim = GetPoseAnim();
	if (!Anim)
	{
		return;
	}
	const float Speed = bOnLadder ? 0.0f : static_cast<float>(GetVelocity().Size2D());
	const int32 Gait = Speed < 12.0f ? 0 : (Speed < 235.0f ? 1 : 2);
	if (Gait != PoseGait)
	{
		static const TCHAR* Clips[] = {
			TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"),
			TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"),
			TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd")
		};
		Anim->PlayPose(LoadObject<UAnimSequence>(nullptr, Clips[Gait]), 0.0f, true, 1.0f, PoseGait < 0 ? 0.0f : 0.22f);
		PoseGait = Gait;
	}
	// Adımlar yerde kaymasın: oynatma hızı yürüme hızını izler
	Anim->SetPoseRate(Gait == 0 ? 1.0f : FMath::Clamp(Speed / (Gait == 1 ? 165.0f : 420.0f), 0.6f, 1.7f));
}

void AFirefighterCharacter::WakeUpFromBed()
{
	if (!bIsSleepingInBed)
	{
		return;
	}

	bIsSleepingInBed = false;

	// Gözünü ovuşturur, doğrulur, yatağın kenarına oturur ve ayağa kalkar
	constexpr float Rate = 1.15f;
	constexpr float StartTime = 0.1f;
	bGettingOutOfBed = true;
	BedElapsed = 0.0f;
	BedDuration = (5.2f - StartTime) / Rate;
	ActionQueue.Empty();
	bHasActionFocus = false;
	bHasActionMoveTarget = false;
	ActionLockTimer = BedDuration;
	if (UVictimAnimInstance* BedAnim = GetMesh() ? Cast<UVictimAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr)
	{
		BedAnim->PlayPose(BedGetUpSequence, StartTime, false, Rate, 0.35f);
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

	if (IsActionLocked())
	{
		TargetSpeed = 0.0f;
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
			PASSAlarmReason = TEXT("Oksijen azaldı, temiz havaya çık");
		}
		else if (Health <= 25.0f)
		{
			bTriggerPASS = true;
			PASSAlarmReason = TEXT("Sağlığın kritik, hemen dışarı çık");
		}
		else if (MotionlessHazardSeconds >= 14.0f)
		{
			bTriggerPASS = true;
			PASSAlarmReason = TEXT("Hareketsiz kaldın, hareket et");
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
			EquippedExtinguisher->ExtinguisherMesh->SetVisibility(false);
		}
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
	if (AxeCooldown > 0.0f || IsActionLocked() || !GetWorld())
	{
		return;
	}

	// Baltayı omuz üstünden savur; darbe, balta hedefe indiği anda işlenir
	constexpr float Rate = 1.35f;
	FActionClip Swing;
	Swing.Path = TEXT("/Game/FireSimulation/Animations/AS_Itfaiyeci_BaltaVurma.AS_Itfaiyeci_BaltaVurma");
	Swing.Duration = 1.40f / Rate;
	Swing.Rate = Rate;
	const FVector SwingFocus = GetActorLocation() + FRotator(0.0f, GetControlRotation().Yaw, 0.0f).Vector() * 200.0f;
	StartActionSequence({ Swing }, &SwingFocus);
	AxeCooldown = Swing.Duration + 0.05f;
	AxeImpactTimer = 0.62f / Rate;
}

void AFirefighterCharacter::PerformAxeImpact()
{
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
		ViewLoc = GetActorLocation() + FVector(0, 0, 60.0f);
		ViewRot = GetActorRotation();
	}

	// Kamera karakterin arkasında: menzil kameradan değil, karakterden ölçülür
	const float CameraBack = FVector::Dist(ViewLoc, GetActorLocation());
	const FVector TraceEnd = ViewLoc + (ViewRot.Vector() * (CameraBack + AxeReachDistance));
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

			const FString Label = SceneNames::Get(HitActor);
			if (Label.Contains(TEXT("Door"), ESearchCase::IgnoreCase) && !Label.Contains(TEXT("Doorway"), ESearchCase::IgnoreCase))
			{
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), Hit.ImpactPoint, 0.9f * UFireAudioHelper::GetEffectiveVolume());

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

				return;
			}
			else if (Label.Contains(TEXT("Window"), ESearchCase::IgnoreCase))
			{
				UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetGlassBreakSound(), Hit.ImpactPoint, 0.8f * UFireAudioHelper::GetEffectiveVolume());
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

	// Sert yüzeye balta darbesi sesi (boşa savurma sessizdir)
	if (Hit.bBlockingHit)
	{
		UGameplayStatics::PlaySoundAtLocation(this, UFireAudioHelper::GetDoorBreachSound(), Hit.ImpactPoint, 0.35f * UFireAudioHelper::GetEffectiveVolume(), 1.25f);
	}
}

void AFirefighterCharacter::InitializeAxeMesh()
{
	USkeletalMeshComponent* Body = GetMesh();
	UStaticMesh* AxeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Fab/Firefighter_wood_axe/axe1.axe1"));
	if (!Body || !AxeMesh || AxeMeshComponent || !Body->DoesSocketExist(TEXT("hand_r")))
	{
		return;
	}

	AxeMeshComponent = NewObject<UStaticMeshComponent>(this, TEXT("FF_FireAxe"));
	AxeMeshComponent->SetStaticMesh(AxeMesh);
	AxeMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AxeMeshComponent->SetupAttachment(Body, TEXT("hand_r"));
	AxeMeshComponent->RegisterComponent();
	// Sap başparmak yönünde ilerler, ağız parmakların baktığı yöne döner
	AxeMeshComponent->SetRelativeLocationAndRotation(FVector(-8.0f, -12.0f, -3.0f),
		FRotationMatrix::MakeFromXZ(FVector(0.0f, -1.0f, 0.0f), FVector(1.0f, 0.0f, 0.0f)).Rotator());
	AxeMeshComponent->SetVisibility(false);
}

bool AFirefighterCharacter::PlayActionClip(const FActionClip& Clip)
{
	USkeletalMeshComponent* Body = GetMesh();
	UAnimInstance* Anim = Body ? Body->GetAnimInstance() : nullptr;
	UAnimSequence* Sequence = LoadObject<UAnimSequence>(nullptr, Clip.Path);
	ActionClipTimer = Clip.Duration;
	if (!Anim || !Sequence || !Body->GetSkeletalMeshAsset())
	{
		return false;
	}

	// Animasyon paketlerinin iskelet dosyaları farklı, kemik adları aynı
	if (USkeleton* BodySkeleton = Body->GetSkeletalMeshAsset()->GetSkeleton())
	{
		if (Sequence->GetSkeleton() && Sequence->GetSkeleton() != BodySkeleton)
		{
			BodySkeleton->AddCompatibleSkeleton(Sequence->GetSkeleton());
		}
	}

	const int32 LoopCount = Clip.bLoop ? 200 : 1;
	ActiveActionMontage = Anim->PlaySlotAnimationAsDynamicMontage(Sequence, FName(TEXT("DefaultSlot")),
		0.22f, 0.28f, Clip.Rate, LoopCount, -1.0f, Clip.Start);
	return ActiveActionMontage != nullptr;
}

void AFirefighterCharacter::StartActionSequence(const TArray<FActionClip>& Clips, const FVector* FocusPoint)
{
	if (Clips.IsEmpty())
	{
		return;
	}

	ActionQueue = Clips;
	ActionLockTimer = 0.0f;
	for (const FActionClip& Clip : Clips)
	{
		ActionLockTimer += Clip.Duration;
	}
	bWorkPose = false;
	bHasActionMoveTarget = false;
	bHasActionFocus = (FocusPoint != nullptr);
	if (FocusPoint)
	{
		ActionFocus = *FocusPoint;
	}
	StopExtinguishAction();

	const FActionClip First = ActionQueue[0];
	ActionQueue.RemoveAt(0);
	PlayActionClip(First);
}

void AFirefighterCharacter::UpdateActionAnimations(float DeltaTime)
{
	if (AxeMeshComponent)
	{
		const bool bShowAxe = (ActiveTool == EFirefighterTool::FireAxe) && !bIsSleepingInBed && !AssistedVictim && !bWorkPose
			&& (ActionLockTimer <= 0.0f || AxeCooldown > 0.0f);
		if (AxeMeshComponent->GetVisibleFlag() != bShowAxe)
		{
			AxeMeshComponent->SetVisibility(bShowAxe);
		}
	}

	if (AxeImpactTimer > 0.0f)
	{
		AxeImpactTimer -= DeltaTime;
		if (AxeImpactTimer <= 0.0f)
		{
			PerformAxeImpact();
		}
	}

	// Çalışma duruşu: tuş bırakılınca doğrul
	if (bWorkPose)
	{
		WorkHoldTimer -= DeltaTime;
		if (WorkHoldTimer <= 0.0f)
		{
			FActionClip Stand;
			Stand.Path = TEXT("/Game/MC_Sample/Animations/Drill/am_StandDrillLow_Trans_Stand.am_StandDrillLow_Trans_Stand");
			Stand.Start = 0.25f;
			Stand.Rate = 1.7f;
			Stand.Duration = 0.7f;
			const FVector Focus = ActionFocus;
			StartActionSequence({ Stand }, &Focus);
		}
	}

	if (IsActionLocked())
	{
		if (bHasActionFocus)
		{
			const FVector ToFocus = (ActionFocus - GetActorLocation()).GetSafeNormal2D();
			if (!ToFocus.IsNearlyZero())
			{
				SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, ToFocus.Rotation().Yaw, 0.0f), DeltaTime, 9.0f));
			}
		}
		if (bHasActionMoveTarget)
		{
			FVector Target = ActionMoveTarget;
			Target.Z = GetActorLocation().Z;
			SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Target, DeltaTime, 260.0f), true);
		}
	}

	// Giyinirken kamera yana geçer, hareket görünür
	if (ActionViewTimer > 0.0f)
	{
		ActionViewTimer -= DeltaTime;
		if (AController* Ctrl = GetController())
		{
			Ctrl->SetControlRotation(FMath::RInterpTo(Ctrl->GetControlRotation(), FRotator(-10.0f, ActionViewYaw, 0.0f), DeltaTime, 3.0f));
		}
	}

	if (ActionLockTimer > 0.0f)
	{
		ActionLockTimer -= DeltaTime;
		ActionClipTimer -= DeltaTime;
		if (ActionClipTimer <= 0.0f && ActionQueue.Num() > 0)
		{
			const FActionClip Next = ActionQueue[0];
			ActionQueue.RemoveAt(0);
			PlayActionClip(Next);
		}
		else if (ActionLockTimer <= 0.0f)
		{
			ActionQueue.Empty();
			bHasActionMoveTarget = false;
			if (UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
			{
				if (ActiveActionMontage)
				{
					Anim->Montage_Stop(0.3f, ActiveActionMontage);
				}
			}
			ActiveActionMontage = nullptr;
		}
	}
}

float AFirefighterCharacter::PlayDoorKick(const FVector& DoorCenter)
{
	if (IsActionLocked())
	{
		return 0.0f;
	}

	FActionClip Kick;
	Kick.Path = TEXT("/Game/Free_Interaction_Animation/Animations/Door/anim_OpenDoor_Kick_R.anim_OpenDoor_Kick_R");
	Kick.Duration = 1.05f;
	StartActionSequence({ Kick }, &DoorCenter);

	// Ayağın kapıya değeceği mesafeye geç
	const FVector Away = (GetActorLocation() - DoorCenter).GetSafeNormal2D();
	ActionMoveTarget = DoorCenter + Away * 100.0f;
	bHasActionMoveTarget = !Away.IsNearlyZero();
	return Kick.Duration;
}

float AFirefighterCharacter::PlayDressingAnimation(const FVector& LockerLocation)
{
	constexpr float Rate = 1.5f;
	FActionClip Dress;
	Dress.Path = TEXT("/Game/FireSimulation/Animations/AS_Itfaiyeci_Giyinme.AS_Itfaiyeci_Giyinme");
	Dress.Rate = Rate;
	Dress.Duration = 12.0f / Rate;
	StartActionSequence({ Dress }, &LockerLocation);

	const FVector ToLocker = (LockerLocation - GetActorLocation()).GetSafeNormal2D();
	ActionMoveTarget = LockerLocation - ToLocker * 95.0f;
	bHasActionMoveTarget = !ToLocker.IsNearlyZero();

	// Kamerayı daha boş olan yana al
	const float FaceYaw = ToLocker.Rotation().Yaw;
	float BestFree = -1.0f;
	for (const float Side : { 105.0f, -105.0f })
	{
		const FVector Back = -FRotator(0.0f, FaceYaw + Side, 0.0f).Vector();
		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(this);
		const FVector From = GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);
		const bool bHit = GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, From, From + Back * 320.0f, ECC_Camera, Params);
		const float Free = bHit ? Hit.Distance : 320.0f;
		if (Free > BestFree)
		{
			BestFree = Free;
			ActionViewYaw = FaceYaw + Side;
		}
	}
	ActionViewTimer = 1.6f;
	return Dress.Duration;
}

void AFirefighterCharacter::PlayVictimHandlingAnimation(const FVector& FocusPoint, float Duration)
{
	if (Duration < 1.0f)
	{
		return;
	}

	FActionClip Bend;
	Bend.Path = TEXT("/Game/MC_Sample/Animations/Drill/am_Stand_Trans_StandDrillLow.am_Stand_Trans_StandDrillLow");
	Bend.Rate = 1.6f;
	Bend.Duration = 0.85f;

	FActionClip Stand;
	Stand.Path = TEXT("/Game/MC_Sample/Animations/Drill/am_StandDrillLow_Trans_Stand.am_StandDrillLow_Trans_Stand");
	Stand.Start = 0.2f;
	Stand.Rate = 1.5f;
	Stand.Duration = 0.9f;

	FActionClip Hold;
	Hold.Path = TEXT("/Game/MC_Sample/Animations/Drill/am_StandDrillLow_01_Drill.am_StandDrillLow_01_Drill");
	Hold.Rate = 0.35f;
	Hold.bLoop = true;
	Hold.Duration = Duration - Bend.Duration - Stand.Duration;

	TArray<FActionClip> Clips;
	Clips.Add(Bend);
	if (Hold.Duration > 0.1f)
	{
		Clips.Add(Hold);
	}
	Clips.Add(Stand);
	StartActionSequence(Clips, &FocusPoint);
}

void AFirefighterCharacter::UpdateHoseHoldAnimation(float DeltaTime)
{
	UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Anim || !Move)
	{
		return;
	}

	const bool bHold = bHasTruckHose && ActiveTool == EFirefighterTool::Extinguisher && !IsActionLocked() && !bWorkPose
		&& !AssistedVictim && !bIsSleepingInBed && !IsHidden() && Move->MovementMode == MOVE_Walking;

	// Su sıkarken gövde kameranın baktığı yöne döner, yürürken yan yan gider
	const bool bAimLocked = bHold && bIsSprayingExtinguisher;
	Move->bOrientRotationToMovement = !bAimLocked;
	if (bAimLocked && GetController())
	{
		const FRotator Target(0.0f, GetController()->GetControlRotation().Yaw, 0.0f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Target, DeltaTime, 9.0f));
	}

	int32 NewState = 0;
	const FVector LocalVel = GetActorRotation().UnrotateVector(GetVelocity());
	const float Speed = LocalVel.Size2D();
	if (bHold)
	{
		if (Speed < 20.0f) NewState = 1;
		else if (FMath::Abs(LocalVel.X) >= FMath::Abs(LocalVel.Y)) NewState = (LocalVel.X >= 0.0f) ? 2 : 3;
		else NewState = (LocalVel.Y < 0.0f) ? 4 : 5;
	}

	if (NewState == 0)
	{
		if (HoseHoldState != 0 && HoseHoldMontage)
		{
			Anim->Montage_Stop(0.25f, HoseHoldMontage);
		}
		HoseHoldState = 0;
		HoseHoldMontage = nullptr;
		return;
	}

	if (NewState != HoseHoldState || !HoseHoldMontage || !Anim->Montage_IsPlaying(HoseHoldMontage))
	{
		static const TCHAR* Clips[] = {
			TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"),
			TEXT("/Game/Characters/Mannequins/Anims/Rifle/Walk/MF_Rifle_Walk_Fwd.MF_Rifle_Walk_Fwd"),
			TEXT("/Game/Characters/Mannequins/Anims/Rifle/Walk/MF_Rifle_Walk_Bwd.MF_Rifle_Walk_Bwd"),
			TEXT("/Game/Characters/Mannequins/Anims/Rifle/Walk/MF_Rifle_Walk_Left.MF_Rifle_Walk_Left"),
			TEXT("/Game/Characters/Mannequins/Anims/Rifle/Walk/MF_Rifle_Walk_Right.MF_Rifle_Walk_Right")
		};
		if (UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, Clips[NewState - 1]))
		{
			HoseHoldMontage = Anim->PlaySlotAnimationAsDynamicMontage(Clip, FName(TEXT("DefaultSlot")), 0.22f, 0.22f, 1.0f, 500);
		}
		HoseHoldState = NewState;
	}

	if (HoseHoldMontage && NewState >= 2)
	{
		// Adımlar yerde kaymasın: oynatma hızı yürüme hızını izler
		Anim->Montage_SetPlayRate(HoseHoldMontage, FMath::Clamp(Speed / 230.0f, 0.6f, 1.9f));
	}
}

void AFirefighterCharacter::UpdateCameraView(float DeltaTime)
{
	const UCameraComponent* Cam = GetFollowCamera();
	USpringArmComponent* Boom = GetCameraBoom();
	if (!Cam || !Boom || !GetMesh())
	{
		return;
	}

	// Kazazede taşırken kamera biraz geri ve sağa açılır: iki gövde de görünür
	if (!bIsSleepingInBed && (AssistedVictim || bOnLadder || bCarryCameraActive))
	{
		const bool bCarry = (AssistedVictim != nullptr) || bOnLadder;
		const float ArmGoal = bCarry ? 310.0f : 260.0f;
		const float SideGoal = bCarry ? 62.0f : 45.0f;
		Boom->TargetArmLength = FMath::FInterpTo(Boom->TargetArmLength, ArmGoal, DeltaTime, 4.0f);
		Boom->SocketOffset.Y = FMath::FInterpTo(Boom->SocketOffset.Y, SideGoal, DeltaTime, 4.0f);
		bCarryCameraActive = bCarry || FMath::Abs(Boom->TargetArmLength - ArmGoal) > 1.0f;
	}

	// Kamera duvara dayanıp gövdenin içine girerse model oyuncuya çizilmez (iç yüzeyler görünmez)
	const FVector CamLoc = Cam->GetComponentLocation();
	const FVector Center = GetActorLocation();
	const float BodyDist = FMath::PointDistToSegment(CamLoc, Center - FVector(0.0f, 0.0f, 70.0f), Center + FVector(0.0f, 0.0f, 75.0f));
	const bool bHideBody = !bIsSleepingInBed && BodyDist < (bBodyHiddenFromCamera ? 78.0f : 66.0f);
	if (bHideBody != bBodyHiddenFromCamera)
	{
		bBodyHiddenFromCamera = bHideBody;
		TArray<USceneComponent*> Parts;
		GetMesh()->GetChildrenComponents(true, Parts);
		Parts.Add(GetMesh());
		for (USceneComponent* Part : Parts)
		{
			if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Part))
			{
				Prim->SetOwnerNoSee(bHideBody);
			}
		}
	}

	// Taşınan kazazede kameranın tam önündeyse aynı şekilde gizlenir
	ACivilianVictim* VictimToHide = nullptr;
	if (AssistedVictim && AssistedVictim->VictimSkeletalMesh)
	{
		const FVector VLoc = AssistedVictim->GetActorLocation();
		if (FMath::PointDistToSegment(CamLoc, VLoc - FVector(0.0f, 0.0f, 60.0f), VLoc + FVector(0.0f, 0.0f, 75.0f)) < 55.0f)
		{
			VictimToHide = AssistedVictim;
		}
	}
	if (CameraHiddenVictim.Get() != VictimToHide)
	{
		if (ACivilianVictim* Old = CameraHiddenVictim.Get())
		{
			Old->VictimSkeletalMesh->SetVisibility(true, true);
		}
		if (VictimToHide)
		{
			VictimToHide->VictimSkeletalMesh->SetVisibility(false, true);
		}
		CameraHiddenVictim = VictimToHide;
	}
}

void AFirefighterCharacter::HoldWorkAnimation(const FVector& FocusPoint)
{
	WorkHoldTimer = 0.18f;
	if (bWorkPose || ActionLockTimer > 0.0f)
	{
		return;
	}

	StopExtinguishAction();
	bWorkPose = true;
	bHasActionFocus = true;
	bHasActionMoveTarget = false;
	ActionFocus = FocusPoint;

	FActionClip Work;
	Work.Path = TEXT("/Game/MC_Sample/Animations/Drill/am_StandDrillLow_01_Drill.am_StandDrillLow_01_Drill");
	Work.bLoop = true;
	PlayActionClip(Work);
}

FVector AFirefighterCharacter::GetHandsMidpoint() const
{
	const USkeletalMeshComponent* Body = GetMesh();
	if (!Body)
	{
		return GetActorLocation();
	}
	return (Body->GetSocketLocation(TEXT("hand_l")) + Body->GetSocketLocation(TEXT("hand_r"))) * 0.5f;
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

void AFirefighterCharacter::TryEnterFireTruck()
{
	// Kazazede, merdiven veya kedi taşırken araca binilmez
	if (!GetWorld() || AssistedVictim || bIsSleepingInBed || GetPoseAnim())
	{
		return;
	}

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
	bHoseLastClearValid = false;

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
			// Lans iki avucun arasında durur; yönü bakışı izler ama ellerden kopmaz
			const USkeletalMeshComponent* Body = GetMesh();
			auto Palm = [Body](const TCHAR* Hand, const TCHAR* Finger)
			{
				return FMath::Lerp(Body->GetSocketLocation(Hand), Body->GetSocketLocation(Finger), 0.8f);
			};
			const FVector RightPalm = Palm(TEXT("hand_r"), TEXT("middle_01_r"));
			const FVector LeftPalm = Palm(TEXT("hand_l"), TEXT("middle_01_l"));
			const FRotator BodyRot(0.0f, GetActorRotation().Yaw, 0.0f);
			const FRotator AimDelta = (AimDir.Rotation() - BodyRot).GetNormalized();
			const FRotator NozzleRot(
				FMath::Clamp(AimDelta.Pitch, -35.0f, 35.0f),
				BodyRot.Yaw + FMath::Clamp(AimDelta.Yaw, -35.0f, 35.0f),
				0.0f);
			const FVector Grip = (HoseHoldState > 0) ? (RightPalm + LeftPalm) * 0.5f : RightPalm;
			constexpr float NozzleScale = 0.95f;
			HoseNozzleMesh->SetWorldScale3D(FVector(NozzleScale));
			HoseNozzleMesh->SetWorldLocationAndRotation(Grip - NozzleRot.Vector() * 4.0f * NozzleScale, NozzleRot);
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

	// Hortum, oyuncunun geçtiği yolu izler: son düğüm ile el arasına duvar girince,
	// ikisini de gören son konuma düğüm konur. Böylece hortum duvardan geçmez, kapıdan dolanır.
	auto HoseFloorPoint = [this, &WallQuery](const FVector& From)
	{
		FHitResult Floor;
		if (GetWorld()->LineTraceSingleByChannel(Floor, From, From - FVector(0.0f, 0.0f, 260.0f), ECC_WorldStatic, WallQuery))
		{
			return Floor.ImpactPoint + FVector(0.0f, 0.0f, 28.0f);
		}
		return From - FVector(0.0f, 0.0f, 60.0f);
	};
	auto HosePathClear = [this, &WallQuery](const FVector& From, const FVector& To)
	{
		FHitResult Hit;
		if (!GetWorld()->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_WorldStatic,
			FCollisionShape::MakeSphere(7.0f), WallQuery))
		{
			return true;
		}
		// Çalı, taş ve küçük eşya hortumu tutmaz; yalnızca duvar ve ağaç gibi büyük engeller köşe oluşturur
		const UPrimitiveComponent* Obstacle = Hit.GetComponent();
		return Obstacle && Obstacle->Bounds.BoxExtent.Z < 60.0f;
	};
	const FVector ReelPoint = HoseFloorPoint(TruckReelPos);
	const FVector HandPoint = bHasTruckHose ? HoseFloorPoint(GetActorLocation()) : (DroppedHoseLocation + FVector(0.0f, 0.0f, 24.0f));
	const FVector LastAnchor = (HoseCornerAnchors.Num() > 0) ? HoseCornerAnchors.Last() : ReelPoint;
	if (HosePathClear(LastAnchor, HandPoint))
	{
		HoseLastClearPoint = HandPoint;
		bHoseLastClearValid = true;

		// Geri dönülünce gereksiz kalan düğümü çöz
		if (HoseCornerAnchors.Num() > 0)
		{
			const FVector PrevAnchor = (HoseCornerAnchors.Num() >= 2) ? HoseCornerAnchors[HoseCornerAnchors.Num() - 2] : ReelPoint;
			if (HosePathClear(PrevAnchor, HandPoint))
			{
				HoseCornerAnchors.Pop();
			}
		}
	}
	else if (HoseCornerAnchors.Num() < 32)
	{
		const FVector NewCorner = bHoseLastClearValid ? HoseLastClearPoint : HandPoint;
		if (FVector::Dist(NewCorner, LastAnchor) > 15.0f)
		{
			HoseCornerAnchors.Add(NewCorner);
		}
		HoseLastClearPoint = HandPoint;
		bHoseLastClearValid = true;
	}

	// Ortada gereksiz kalan düğümleri de çöz; yoksa hortum boyu olduğundan uzun sayılır (her karede bir düğüme bakılır)
	if (HoseCornerAnchors.Num() > 1)
	{
		const int32 Mid = static_cast<int32>(GFrameCounter % (HoseCornerAnchors.Num() - 1));
		const FVector Before = (Mid > 0) ? HoseCornerAnchors[Mid - 1] : ReelPoint;
		if (HosePathClear(Before, HoseCornerAnchors[Mid + 1]))
		{
			HoseCornerAnchors.RemoveAt(Mid);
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
	}

	// Maksimum hortum uzunluğu kısıtı
	if (bHasTruckHose && TotalPathLen > MaxHoseLengthCm)
	{
		const FVector PullTarget = (ControlNodes.Num() >= 2) ? ControlNodes[ControlNodes.Num() - 2] : TruckReelPos;
		const FVector PullBackDir = (PullTarget - EndPos).GetSafeNormal2D();
		// Hortum gergin: yalnızca daha uzağa gitmeyi keser. Oyuncu olduğu yerde serbestçe döner, yana ve geri yürür
		const float Overshoot = TotalPathLen - MaxHoseLengthCm;
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			const float OutwardSpeed = FVector::DotProduct(Move->Velocity, -PullBackDir);
			if (OutwardSpeed > 0.0f)
			{
				Move->Velocity += PullBackDir * OutwardSpeed;
			}
		}
		if (Overshoot > 15.0f)
		{
			AddActorWorldOffset(PullBackDir * FMath::Min(Overshoot - 15.0f, 180.0f * DeltaTime), true);
		}
	}

	// 4. Örnek noktalar: her düğüm mutlaka bir örnek noktadır, böylece hortum köşeyi kesip duvara girmez
	const int32 NumPts = PhysicalHoseSegments.Num() + 1;
	const int32 NumLegs = ControlNodes.Num() - 1;
	TArray<FVector> SampledPts;
	SampledPts.Reserve(NumPts);
	SampledPts.Add(ControlNodes[0]);
	int32 SegmentsLeft = NumPts - 1;
	float LengthLeft = TotalPathLen;
	for (int32 Leg = 0; Leg < NumLegs; ++Leg)
	{
		const float LegLen = FVector::Dist(ControlNodes[Leg], ControlNodes[Leg + 1]);
		const int32 LegsAfter = NumLegs - Leg - 1;
		int32 Count = (LegsAfter == 0) ? SegmentsLeft : FMath::RoundToInt(SegmentsLeft * LegLen / FMath::Max(1.0f, LengthLeft));
		Count = FMath::Clamp(Count, 1, FMath::Max(1, SegmentsLeft - LegsAfter));
		for (int32 i = 1; i <= Count; ++i)
		{
			SampledPts.Add(FMath::Lerp(ControlNodes[Leg], ControlNodes[Leg + 1], static_cast<float>(i) / Count));
		}
		SegmentsLeft -= Count;
		LengthLeft -= LegLen;
	}

	// Ara noktaları zemine oturt; uçlar makaradan ve elden yumuşak iner
	float WalkedLen = 0.0f;
	for (int32 p = 1; p + 1 < SampledPts.Num(); ++p)
	{
		WalkedLen += FVector::Dist2D(SampledPts[p - 1], SampledPts[p]);
		FVector& Pt = SampledPts[p];
		FHitResult GroundHit;
		if (GetWorld()->LineTraceSingleByChannel(GroundHit, Pt + FVector(0.0f, 0.0f, 12.0f), Pt - FVector(0.0f, 0.0f, 260.0f), ECC_WorldStatic, WallQuery))
		{
			const float DistToEnd = FMath::Min(WalkedLen, FMath::Max(0.0f, TotalPathLen - WalkedLen));
			const float EndBlend = FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp(DistToEnd / 130.0f, 0.0f, 1.0f));
			Pt.Z = FMath::Lerp(Pt.Z, GroundHit.ImpactPoint.Z + 4.8f, EndBlend);
		}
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

		// Teğet boyu parça boyunu aşmaz: köşede dışarı taşıp duvara girmez
		const float SegLen = SegVec.Size();
		const FVector Tan0 = (i > 0) ? ((P1 - SampledPts[i - 1]) * 0.5f).GetClampedToMaxSize(SegLen) : SegVec;
		const FVector Tan1 = (i + 2 < SampledPts.Num()) ? ((SampledPts[i + 2] - P0) * 0.5f).GetClampedToMaxSize(SegLen) : SegVec;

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
					const FString Lbl = SceneNames::Get(HitAct);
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
			const FString Lbl = SceneNames::Get(Cand);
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



