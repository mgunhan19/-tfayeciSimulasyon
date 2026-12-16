// Copyright Epic Games, Inc. All Rights Reserved.

#include "FirefighterCharacter.h"
#include "FireExtinguisher.h"
#include "FireClassificationDataAsset.h"
#include "FireActor.h"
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
#include "Engine/World.h"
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
#include "Engine/StaticMesh.h"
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
}

void AFirefighterCharacter::BeginPlay()
{
	Super::BeginPlay();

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

			// Yatak sınırlarını dinamik hesapla (tüm 5 haritada tam doğru konumlanır!)
			FVector BedOrigin = FoundPoleActor ? (FoundPoleActor->GetActorLocation() + FVector(-220.0f, 180.0f, FoundPoleActor->TopZ)) : FVector(-5100.0f, -350.0f, 440.0f);
			FVector BedExtent(60.0f, 60.0f, 35.0f);
			if (FoundBedActor)
			{
				FoundBedActor->GetActorBounds(false, BedOrigin, BedExtent);
			}
			const float BedBottomZ = BedOrigin.Z - BedExtent.Z;
			const FVector PoleTopLoc = FoundPoleActor ? (FoundPoleActor->GetActorLocation() + FVector(0.0f, 0.0f, FoundPoleActor->TopZ)) : (BedOrigin + FVector(300.0f, 0.0f, 0.0f));
			FVector DirToPole = (PoleTopLoc - BedOrigin).GetSafeNormal2D();
			if (DirToPole.IsNearlyZero())
			{
				DirToPole = FVector::ForwardVector;
			}

			// Yataktan kalkış noktasını zemin taramasıyla doğrula (asla boşluğa düşmez!)
			FVector CandidateWakeLoc = BedOrigin + DirToPole * FMath::Clamp(FMath::Max(BedExtent.X, BedExtent.Y) + 95.0f, 125.0f, 190.0f);
			CandidateWakeLoc.Z = BedBottomZ + 100.0f;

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
				CandidateWakeLoc = FoundPoleActor->GetActorLocation() + FVector(-140.0f, 0.0f, FoundPoleActor->TopZ + 45.0f);
			}

			SavedBedWakeUpLocation = CandidateWakeLoc;
			SavedBedWakeUpRotation = DirToPole.Rotation();

			// Karakteri yatağın üzerinde uyur/dinlenir pozisyonda başlat
			bIsSleepingInBed = true;
			const FVector LieLoc(BedOrigin.X, BedOrigin.Y, BedBottomZ + 76.0f);
			SetActorLocationAndRotation(LieLoc, SavedBedWakeUpRotation, false, nullptr, ETeleportType::TeleportPhysics);

			if (GetMesh())
			{
				GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -26.0f));
				GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 90.0f));
			}

			if (GetCharacterMovement())
			{
				GetCharacterMovement()->DisableMovement();
				GetCharacterMovement()->Velocity = FVector::ZeroVector;
			}

			if (APlayerController* PC = Cast<APlayerController>(GetController()))
			{
				PC->SetControlRotation(FRotator(-22.0f, SavedBedWakeUpRotation.Yaw, 0.0f));
			}
		}
		else
		{
			bIsSleepingInBed = false;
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
			NewExtinguisher->SetActorHiddenInGame(true);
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
				DroppedHoseLocation = GetActorLocation() - FVector(0.0f, 0.0f, 75.0f);
				if (EquippedExtinguisher)
				{
					EquippedExtinguisher->SetActorHiddenInGame(true);
				}
				if (GEngine)
				{
					GEngine->AddOnScreenDebugMessage(6, 3.5f, FColor::Yellow,
						TEXT("🧯 [HORTUM YERE BIRAKILDI] Tekrar almak için hortum ucunun yanına gelip [R] tuşuna basın!"));
				}
			}
			else if (bHoseDroppedOnGround && ConnectedFireTruck && FVector::Dist2D(GetActorLocation(), DroppedHoseLocation) < 340.0f)
			{
				// Yere bırakılmış hortum ucunun yanındayken R -> Hortumu yerden tekrar al!
				bHoseDroppedOnGround = false;
				bHasTruckHose = true;
				bHoseValveOpen = true;
				if (EquippedExtinguisher)
				{
					EquippedExtinguisher->SetActorHiddenInGame(true); // Kırmızı el tüpü gizli kalsın, sadece hortum nozulu aktif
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
							if (EquippedExtinguisher)
							{
								EquippedExtinguisher->SetActorHiddenInGame(true); // El tüpü silindiri görünmesin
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

	// Yüksek Basınçlı Yangın Hortumu Çekilmişse (veya Yere Bırakılmışsa) Fiziksel Sarkmalı Hortum Hattını Çiz
	if ((bHasTruckHose || bHoseDroppedOnGround) && ConnectedFireTruck && GetWorld())
	{
		const FVector EndPos = bHasTruckHose ? (GetActorLocation() + FVector(0.0f, 0.0f, 22.0f)) : (DroppedHoseLocation + FVector(0.0f, 0.0f, 12.0f));
		const FVector TruckReelPos = ConnectedFireTruck->GetActorLocation() + ConnectedFireTruck->GetActorRotation().RotateVector(FVector(-280.0f, 0.0f, 45.0f));
		const float HoseDist = FVector::Dist(EndPos, TruckReelPos);

		// Uzunluk sınırı kontrolü (sadece oyuncu hortumu elinde taşırken)
		if (bHasTruckHose && HoseDist > MaxHoseLengthCm)
		{
			const FVector PullBackDir = (TruckReelPos - EndPos).GetSafeNormal2D();
			AddActorWorldOffset(PullBackDir * (HoseDist - MaxHoseLengthCm + 15.0f), true);
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(6, 1.2f, FColor::Red,
					FString::Printf(TEXT("⚠️ [HORTUM MAKSİMUM UZUNLUK: %.0fm] İtfaiye aracını olay yerine daha yakın park edin!"), MaxHoseLengthCm * 0.01f));
			}
		}

		// 12 segmentli gerçekçi yerçekimi sarkmalı (catenary) hortum çizimi
		const int32 NumSegs = 12;
		const FColor HoseColor = bHasTruckHose ? FColor(245, 195, 35) : FColor(210, 160, 45);
		FVector PrevPt = TruckReelPos;
		for (int32 s = 1; s <= NumSegs; ++s)
		{
			const float Alpha = (float)s / (float)NumSegs;
			FVector Pt = FMath::Lerp(TruckReelPos, EndPos, Alpha);
			const float Sag = FMath::Sin(Alpha * PI) * FMath::Clamp(HoseDist * 0.08f, 18.0f, 95.0f);
			Pt.Z = FMath::Max(6.0f, Pt.Z - Sag);
			DrawDebugLine(GetWorld(), PrevPt, Pt, HoseColor, false, -1.0f, 0, 7.0f);
			PrevPt = Pt;
		}

		// Hortum yere bırakılmışsa yerde belirgin bir nozul halkası göster ([R] ile geri al)
		if (bHoseDroppedOnGround)
		{
			DrawDebugSphere(GetWorld(), EndPos, 24.0f, 10, FColor(255, 220, 40), false, -1.0f, 0, 3.0f);
		}
	}

	// Sağlık, ısı, oksijen ve SCBA nefes güncellemesi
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
		EquippedExtinguisher->SetActorHiddenInGame(true); // Kırmızı el tüpü gizli, hortum hattı + su püskürtme aktif!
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

	auto AttachPart = [&](const TCHAR* CompName, FName SocketName, UStaticMesh* PartMesh, UMaterialInterface* Mat, const FVector& Loc, const FRotator& Rot, const FVector& Scale)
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
	};

	// 1. KIRMIZI İTFAİYE KASKI + ÖN ARMA ("57") + SCBA YÜZ MASKESİ (head soketi)
	if (CharacterMesh->DoesSocketExist(TEXT("head")))
	{
		// Kırmızı kask kubbesi
		AttachPart(TEXT("FF_HelmetDome"), TEXT("head"), SphereMesh, RedHelmetMat,
			FVector(12.0f, 0.0f, 0.0f), FRotator::ZeroRotator, FVector(0.25f, 0.24f, 0.27f));
		// Geniş kırmızı kask siperliği (kenarlık)
		AttachPart(TEXT("FF_HelmetBrim"), TEXT("head"), CylMesh, RedHelmetMat,
			FVector(6.5f, -2.5f, 0.0f), FRotator(0.0f, 0.0f, 90.0f), FVector(0.32f, 0.36f, 0.025f));
		// Ön siyah kalkan plakası + gümüş 57 çerçevesi
		AttachPart(TEXT("FF_HelmetShield"), TEXT("head"), CubeMesh, BlackGearMat,
			FVector(14.5f, 12.8f, 0.0f), FRotator(0.0f, 0.0f, -12.0f), FVector(0.11f, 0.02f, 0.09f));
		AttachPart(TEXT("FF_HelmetBadge"), TEXT("head"), CubeMesh, ShieldSilverMat,
			FVector(14.5f, 13.8f, 0.0f), FRotator(0.0f, 0.0f, -12.0f), FVector(0.06f, 0.01f, 0.06f));
		// SCBA tam yüz cam maskesi & solunum regülatörü
		AttachPart(TEXT("FF_SCBAMask"), TEXT("head"), SphereMesh, VisorMat,
			FVector(3.5f, 9.5f, 0.0f), FRotator::ZeroRotator, FVector(0.15f, 0.12f, 0.16f));
		AttachPart(TEXT("FF_SCBARegulator"), TEXT("head"), CylMesh, BlackGearMat,
			FVector(-1.5f, 14.5f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.065f, 0.065f, 0.07f));
	}

	// 2. DİKEY SCBA SIRT OKSİJEN TÜPÜ + GÖĞÜS FENERİ + OMUZ TELSİZİ (spine_03 soketi — SKM_Quinn'de X ekseni yukarı, Y öne bakar!)
	const FName SpineSocket = CharacterMesh->DoesSocketExist(TEXT("spine_03")) ? TEXT("spine_03") : TEXT("spine_02");
	if (CharacterMesh->DoesSocketExist(SpineSocket))
	{
		// Sırt plaka & DİKEY SCBA oksijen tüpü (Pitch=90 ile silindir Z ekseni kemik X yukarı eksenine hizalanır!)
		AttachPart(TEXT("FF_SCBABackplate"), SpineSocket, CubeMesh, BlackGearMat,
			FVector(4.0f, -15.5f, 0.0f), FRotator::ZeroRotator, FVector(0.36f, 0.06f, 0.24f));
		AttachPart(TEXT("FF_SCBATank"), SpineSocket, CylMesh, TankSlateMat,
			FVector(4.0f, -22.5f, 0.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.14f, 0.14f, 0.42f));
		AttachPart(TEXT("FF_SCBAValve"), SpineSocket, CylMesh, ShieldSilverMat,
			FVector(27.0f, -22.5f, 0.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.05f, 0.05f, 0.08f));

		// Sağ göğüste kırmızı acil müdahale feneri (Referans Görsel 3)
		AttachPart(TEXT("FF_ChestFlashlight"), SpineSocket, CylMesh, RedHelmetMat,
			FVector(6.0f, 15.0f, 10.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.045f, 0.045f, 0.13f));
		// Sol omuzda mavi telsiz mikrofonu (Referans Görsel 3)
		AttachPart(TEXT("FF_ShoulderRadio"), SpineSocket, CubeMesh, RadioBlueMat,
			FVector(14.0f, 13.5f, -10.0f), FRotator(0.0f, 15.0f, 20.0f), FVector(0.075f, 0.045f, 0.065f));
	}
}

void AFirefighterCharacter::EquipFireHoseFromTruck(AFireTruckVehicle* Truck)
{
	ConnectedFireTruck = Truck;
	bHasTruckHose = true;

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

	// Sağlık çok düştüğünde hafif yorgunluk yavaşlaması
	if (Health < 30.0f)
	{
		TargetSpeed *= 0.78f;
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

	for (TActorIterator<AFireActor> It(World); It; ++It)
	{
		if (It->IsExtinguished())
		{
			continue;
		}

		const float Dist = FVector::Dist(GetActorLocation(), It->GetActorLocation());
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

	// Duman altında eğilmek (Crouch) üst duman katmanından %55 koruma sağlar
	const float CrouchProtection = bIsCrouchingLow ? 0.45f : 1.0f;
	const bool bEffectivelyInSmoke = bIsInSmokeZone || (NearbySmoke > 0.18f);

	// 1. Vücut sıcaklığı güncellemesi
	if (MaxNearbyHeat > 60.0f)
	{
		const float TargetTemp = FMath::Clamp(37.0f + (MaxNearbyHeat * 0.11f) * CrouchProtection, 37.0f, 95.0f);
		BodyTemperature = FMath::FInterpTo(BodyTemperature, TargetTemp, DeltaTime, 0.8f);
	}
	else
	{
		BodyTemperature = FMath::Max(37.0f, BodyTemperature - (CoolingRecoveryRate * DeltaTime));
	}

	// 2. Oksijen tüpü ve SCBA nefes sesi
	if (bEffectivelyInSmoke)
	{
		const float Drain = OxygenDepletionRate * FMath::Max(0.4f, NearbySmoke) * CrouchProtection;
		OxygenPercent = FMath::Max(0.0f, OxygenPercent - Drain * DeltaTime);

		if (SCBABreathAudio)
		{
			if (!SCBABreathAudio->GetSound())
			{
				SCBABreathAudio->SetSound(UFireAudioHelper::GetSCBABreathSound());
			}
			SCBABreathAudio->SetVolumeMultiplier(0.28f * UFireAudioHelper::GetEffectiveVolume());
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
		EquippedExtinguisher->SetActorHiddenInGame(ActiveTool != EFirefighterTool::Extinguisher);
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

	if (GetWorld())
	{
		for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It)
		{
			FPostProcessSettings& S = It->Settings;
			if (bIsThermalVisionActive)
			{
				S.bOverride_ColorSaturation = true;
				S.ColorSaturation = FVector4(0.35f, 0.35f, 0.65f, 1.0f);
				S.bOverride_ColorGain = true;
				S.ColorGain = FVector4(0.45f, 0.65f, 1.35f, 1.0f);
				S.bOverride_ColorContrast = true;
				S.ColorContrast = FVector4(1.35f, 1.35f, 1.35f, 1.0f);
			}
			else
			{
				S.bOverride_ColorSaturation = false;
				S.bOverride_ColorGain = false;
				S.bOverride_ColorContrast = false;
			}
			break;
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(62, 3.0f, bIsThermalVisionActive ? FColor::Cyan : FColor::Silver,
			bIsThermalVisionActive
				? TEXT("📡 [TERMAL KAMERA AÇIK] Duman içinden yangın ve kazazede ısı imzaları taranıyor!")
				: TEXT("📡 [TERMAL KAMERA KAPALI] Normal görüşe dönüldü."));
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

				// Kapı arkasındaki kapalı odada oksijeni düşük yangın varsa Backdraft kontrolü
				for (TActorIterator<AFireActor> FireIt(GetWorld()); FireIt; ++FireIt)
				{
					if (!FireIt->IsExtinguished() && FireIt->bIsEnclosedRoom &&
						FireIt->RoomOxygenLevel <= FireIt->BackdraftOxygenThreshold &&
						FVector::Dist(FireIt->GetActorLocation(), Hit.ImpactPoint) < 600.0f)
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
				if (GEngine)
				{
					GEngine->AddOnScreenDebugMessage(63, 4.0f, FColor::Cyan, TEXT("💨 [CAM KIRILDI!] Havalandırma açıldı, duman tahliyesi hızlanıyor!"));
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


