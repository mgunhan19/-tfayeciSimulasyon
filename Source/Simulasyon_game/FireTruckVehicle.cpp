// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireTruckVehicle.h"
#include "FirefighterCharacter.h"
#include "FireAudioHelper.h"
#include "FireActor.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "FireSimulationHUD.h"
#include "UObject/ConstructorHelpers.h"

AFireTruckVehicle::AFireTruckVehicle()
{
	PrimaryActorTick.bCanEverTick = true;

	// 1. Kutu Çarpışma Gövdesi (Root) - Karakteri engeller (içinden geçmez), kameraya takılmaz
	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	RootComponent = BoxCollision;
	BoxCollision->SetBoxExtent(FVector(310.0f, 115.0f, 95.0f));
	BoxCollision->SetCollisionProfileName(TEXT("Vehicle"));
	BoxCollision->SetCollisionResponseToAllChannels(ECR_Block);
	BoxCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);    // Karakter aracın içinden geçemesin!
	BoxCollision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); // Kamera asla takılmaz!
	BoxCollision->SetSimulatePhysics(false);

	// 2. İtfaiye Aracı Statik Modeli (Gerçekçi İtfaiye Modeli — Tüm haritalarda görünür, kabin +X ileri bakar!)
	TruckMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TruckMesh"));
	TruckMesh->SetupAttachment(RootComponent);
	TruckMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
	TruckMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	TruckMesh->SetCollisionProfileName(TEXT("NoCollision"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> TruckMeshFinder(TEXT("/Game/FireSimulation/Vehicle/Gercekci_itfaye.Gercekci_itfaye"));
	if (TruckMeshFinder.Succeeded())
	{
		TruckMesh->SetStaticMesh(TruckMeshFinder.Object);
	}

	// 3. Dış Takip Kamerası ve Kolu (Third-Person Chase Camera)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetRelativeLocation(FVector(-80.0f, 0.0f, 260.0f));
	CameraBoom->TargetArmLength = 1050.0f;
	CameraBoom->SetRelativeRotation(FRotator(-12.0f, 0.0f, 0.0f));
	CameraBoom->bDoCollisionTest = false; // ASLA aracın veya garajın içine sıkışmasın!
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 8.0f;
	CameraBoom->bInheritPitch = true;
	CameraBoom->bInheritYaw = true;
	CameraBoom->bInheritRoll = false;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = 90.0f;

	// 4. Ön Kokpit / Sürücü Kamerası (First-Person Windshield / Hood Camera)
	HoodCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("HoodCamera"));
	HoodCamera->SetupAttachment(RootComponent);
	HoodCamera->SetRelativeLocation(FVector(360.0f, 0.0f, 160.0f));
	HoodCamera->SetRelativeRotation(FRotator(-4.0f, 0.0f, 0.0f));
	HoodCamera->FieldOfView = 95.0f;
	HoodCamera->bAutoActivate = false;

	// 5. Ön Farlar (Dengeli, göz almayan Candelas aydınlatma)
	HeadlightLeft = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightLeft"));
	HeadlightLeft->SetupAttachment(RootComponent);
	HeadlightLeft->SetRelativeLocation(FVector(420.0f, -80.0f, 0.0f));
	HeadlightLeft->SetRelativeRotation(FRotator(-5.0f, 0.0f, 0.0f));
	HeadlightLeft->SetLightColor(FLinearColor(1.0f, 0.95f, 0.85f));
	HeadlightLeft->IntensityUnits = ELightUnits::Candelas;
	HeadlightLeft->Intensity = 180.0f;
	HeadlightLeft->AttenuationRadius = 2400.0f;
	HeadlightLeft->InnerConeAngle = 25.0f;
	HeadlightLeft->OuterConeAngle = 45.0f;

	HeadlightRight = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightRight"));
	HeadlightRight->SetupAttachment(RootComponent);
	HeadlightRight->SetRelativeLocation(FVector(420.0f, 80.0f, 0.0f));
	HeadlightRight->SetRelativeRotation(FRotator(-5.0f, 0.0f, 0.0f));
	HeadlightRight->SetLightColor(FLinearColor(1.0f, 0.95f, 0.85f));
	HeadlightRight->IntensityUnits = ELightUnits::Candelas;
	HeadlightRight->Intensity = 180.0f;
	HeadlightRight->AttenuationRadius = 2400.0f;
	HeadlightRight->InnerConeAngle = 25.0f;
	HeadlightRight->OuterConeAngle = 45.0f;

	// 6. Tepe Acil Durum Flaşörleri (Kırmızı & Mavi Çakar Işıklar)
	SirenLightRed = CreateDefaultSubobject<UPointLightComponent>(TEXT("SirenLightRed"));
	SirenLightRed->SetupAttachment(RootComponent);
	SirenLightRed->SetRelativeLocation(FVector(180.0f, -85.0f, 160.0f));
	SirenLightRed->SetLightColor(FLinearColor(1.0f, 0.05f, 0.05f));
	SirenLightRed->IntensityUnits = ELightUnits::Candelas;
	SirenLightRed->Intensity = 0.0f;
	SirenLightRed->AttenuationRadius = 800.0f;
	SirenLightRed->SetCastShadows(false);

	SirenLightBlue = CreateDefaultSubobject<UPointLightComponent>(TEXT("SirenLightBlue"));
	SirenLightBlue->SetupAttachment(RootComponent);
	SirenLightBlue->SetRelativeLocation(FVector(180.0f, 85.0f, 160.0f));
	SirenLightBlue->SetLightColor(FLinearColor(0.05f, 0.25f, 1.0f));
	SirenLightBlue->IntensityUnits = ELightUnits::Candelas;
	SirenLightBlue->Intensity = 0.0f;
	SirenLightBlue->AttenuationRadius = 800.0f;
	SirenLightBlue->SetCastShadows(false);

	// 7. Siren ve Dizel Motor Sesi
	SirenAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SirenAudio"));
	SirenAudio->SetupAttachment(RootComponent);
	SirenAudio->bAutoActivate = false;

	EngineAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineAudio"));
	EngineAudio->SetupAttachment(RootComponent);
	EngineAudio->bAutoActivate = false;

	// 8. Etkileşim Alanları: Sürücü Kapısı & Hortum Makarası
	DriverDoorZone = CreateDefaultSubobject<USphereComponent>(TEXT("DriverDoorZone"));
	DriverDoorZone->SetupAttachment(RootComponent);
	DriverDoorZone->SetRelativeLocation(FVector(180.0f, -180.0f, -20.0f));
	DriverDoorZone->SetSphereRadius(200.0f);
	DriverDoorZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	DriverDoorZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	HoseReelZone = CreateDefaultSubobject<USphereComponent>(TEXT("HoseReelZone"));
	HoseReelZone->SetupAttachment(RootComponent);
	HoseReelZone->SetRelativeLocation(FVector(-350.0f, -165.0f, 0.0f));
	HoseReelZone->SetSphereRadius(200.0f);
	HoseReelZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	HoseReelZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AFireTruckVehicle::BeginPlay()
{
	Super::BeginPlay();

	// 1. Sahnede kullanıcının eklediği 'Gercekci_itfaye' aktörünü bul ve bağla
	if (GetWorld())
	{
		AActor* FoundUserTruck = nullptr;
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			AActor* A = *It;
			if (A == this) continue;

			const FString Label = A->GetActorLabel();
			const FString Name = A->GetName();
			if (Label.Contains(TEXT("Gercekci_itfaye"), ESearchCase::IgnoreCase) ||
				Name.Contains(TEXT("Gercekci_itfaye"), ESearchCase::IgnoreCase) ||
				Label.Contains(TEXT("itfaye"), ESearchCase::IgnoreCase) ||
				Name.Contains(TEXT("itfaye"), ESearchCase::IgnoreCase) ||
				Label.Contains(TEXT("itfaiye"), ESearchCase::IgnoreCase) ||
				Name.Contains(TEXT("itfaiye"), ESearchCase::IgnoreCase))
			{
				FoundUserTruck = A;
				break;
			}
		}

		if (FoundUserTruck)
		{
			AttachedUserTruck = FoundUserTruck;

			// Kullanıcının modelinin boyutlarını al
			FVector ModelOrigin, ModelExtent;
			FoundUserTruck->GetActorBounds(false, ModelOrigin, ModelExtent);

			CalculatedBoxZ = FMath::Clamp(ModelExtent.Z * 0.70f, 90.0f, 150.0f);

			// Modelin yönünü tespit et:
			// Blender modellerinde aracın uzunluğu Y ekseninde ve burnu -Y yönündedir
			bool bModelAlongY = (ModelExtent.Y > ModelExtent.X);
			if (UStaticMeshComponent* TruckSMC = FoundUserTruck->FindComponentByClass<UStaticMeshComponent>())
			{
				if (TruckSMC->GetStaticMesh())
				{
					const FBoxSphereBounds MeshLocalBounds = TruckSMC->GetStaticMesh()->GetBounds();
					if (MeshLocalBounds.BoxExtent.Y > MeshLocalBounds.BoxExtent.X)
					{
						bModelAlongY = true;
					}
				}
			}

			CalculatedBoxZ = FMath::Clamp(ModelExtent.Z * 0.72f, 85.0f, 130.0f);
			const float ModelLen = FMath::Max(ModelExtent.X, ModelExtent.Y);
			const float ModelWid = FMath::Min(ModelExtent.X, ModelExtent.Y);
			const float HalfLength = FMath::Clamp(ModelLen * 0.90f, 260.0f, 410.0f);
			const float HalfWidth = FMath::Clamp(ModelWid * 0.88f, 105.0f, 145.0f);

			// Aracın yönünü daima garaj kapısından dışarıya (hedef apartmana doğru: +X) hizala
			const FVector DirToHouse = (TargetHouseLocation - ModelOrigin).GetSafeNormal2D();
			const FRotator VehicleAlignedRot = DirToHouse.Rotation();

			BoxCollision->SetBoxExtent(FVector(HalfLength, HalfWidth, CalculatedBoxZ));
			BoxCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);    // Karakter gövdeden/tekerlekten geçemesin
			BoxCollision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

			// BoxCollision tabanını zemine tam oturt (havada yüzmeyi engeller)
			const float GroundLevel = ModelOrigin.Z - ModelExtent.Z;
			const FVector ElevatedLoc(ModelOrigin.X, ModelOrigin.Y, GroundLevel + CalculatedBoxZ + 4.0f);
			SetActorLocationAndRotation(ElevatedLoc, VehicleAlignedRot);

			// StaticMeshActor'ün ve bileşenlerinin Mobility'sini 'Movable' yap
			if (USceneComponent* UserRoot = FoundUserTruck->GetRootComponent())
			{
				UserRoot->SetMobility(EComponentMobility::Movable);
			}

			TArray<USceneComponent*> AllSceneComps;
			FoundUserTruck->GetComponents<USceneComponent>(AllSceneComps);
			for (USceneComponent* SceneComp : AllSceneComps)
			{
				if (SceneComp)
				{
					SceneComp->SetMobility(EComponentMobility::Movable);
				}
			}

			// Kullanıcının modelindeki bileşenlerin çarpışmasını devre dışı bırak (kendi kendine takılmayı önle)
			TArray<UPrimitiveComponent*> PrimComps;
			FoundUserTruck->GetComponents<UPrimitiveComponent>(PrimComps);
			for (UPrimitiveComponent* Prim : PrimComps)
			{
				if (Prim)
				{
					Prim->SetMobility(EComponentMobility::Movable);
					Prim->SetCollisionResponseToAllChannels(ECR_Ignore);
				}
			}

			// Modeli bu itfaiye aracının gövdesine bağla
			FoundUserTruck->AttachToComponent(BoxCollision, FAttachmentTransformRules::KeepWorldTransform);

			// Kendi geçici kutu modelimizi gizle, kullanıcının gerçekçi modeli görünsün!
			if (TruckMesh)
			{
				TruckMesh->SetVisibility(false, true);
			}

			// Kameraları aracın burnuna göre tam kalibre et
			const float CamForwardDist = HalfLength * 0.85f;
			const float CamTopZ = ModelExtent.Z * 0.80f;
			if (HoodCamera)
			{
				HoodCamera->SetRelativeLocation(FVector(CamForwardDist, 0.0f, CamTopZ));
				HoodCamera->SetRelativeRotation(FRotator(-4.0f, 0.0f, 0.0f));
			}
			if (CameraBoom)
			{
				CameraBoom->SetRelativeLocation(FVector(-HalfLength * 0.20f, 0.0f, ModelExtent.Z * 1.55f));
				CameraBoom->TargetArmLength = FMath::Max(1050.0f, HalfLength * 2.4f);
				CameraBoom->SetRelativeRotation(FRotator(-12.0f, 0.0f, 0.0f));
			}
		}
	}

	// 2. İtfaiye siren ve dizel motor sesini 3D spatialization & attenuation ile hazırla
	if (SirenAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(SirenAudio, EFireAudioCategory::Vehicle);
		SirenAudio->SetSound(UFireAudioHelper::GetFireTruckSirenSound());
		bSirensActive = false;
		SirenAudio->Stop();
	}

	if (EngineAudio)
	{
		UFireAudioHelper::ConfigureAudioComponent(EngineAudio, EFireAudioCategory::Vehicle);
		EngineAudio->SetSound(UFireAudioHelper::GetFireTruckEngineSound());
		EngineAudio->SetVolumeMultiplier(0.0f);
		EngineAudio->Stop();
	}

	// 2.5. Eğer haritada ayrı AttachedUserTruck yoksa kendi TruckMesh'imizi zemine tam oturt!
	if (!AttachedUserTruck && GetWorld())
	{
		FHitResult StartGroundHit;
		FCollisionQueryParams StartParams;
		StartParams.AddIgnoredActor(this);
		const FVector SStart = GetActorLocation() + FVector(0.0f, 0.0f, 180.0f);
		const FVector SEnd = GetActorLocation() - FVector(0.0f, 0.0f, 500.0f);
		if (GetWorld()->LineTraceSingleByChannel(StartGroundHit, SStart, SEnd, ECC_WorldStatic, StartParams))
		{
			FVector FixedLoc = GetActorLocation();
			FixedLoc.Z = StartGroundHit.ImpactPoint.Z + CalculatedBoxZ + 4.0f;
			SetActorLocation(FixedLoc, false);
		}
		if (TruckMesh)
		{
			TruckMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -(CalculatedBoxZ + 4.0f)));
			TruckMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		}
	}

	// 3. Gercekci_itfaye aracının eksik/boş materyal slotlarını PBR renk/emissive ile onar
	ApplyRealisticTruckMaterials();
}

void AFireTruckVehicle::ApplyRealisticTruckMaterials()
{
	AActor* TargetActor = AttachedUserTruck ? AttachedUserTruck : this;
	TArray<UStaticMeshComponent*> MeshComps;
	TargetActor->GetComponents<UStaticMeshComponent>(MeshComps);

	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	struct FTruckMatSpec
	{
		const TCHAR* Key;
		FLinearColor Color;
		float Metallic;
		float Roughness;
		FLinearColor Emissive;
	};

	static const FTruckMatSpec Specs[] = {
		{ TEXT("Boya_Kirmizi"),    FLinearColor(0.85f, 0.03f, 0.03f), 0.15f, 0.25f, FLinearColor::Black },
		{ TEXT("Kirmizi_Yazi"),    FLinearColor(0.80f, 0.02f, 0.02f), 0.05f, 0.35f, FLinearColor::Black },
		{ TEXT("Beyaz_Serit"),     FLinearColor(0.95f, 0.95f, 0.95f), 0.00f, 0.35f, FLinearColor::Black },
		{ TEXT("Reflektif_Serit"), FLinearColor(0.98f, 0.92f, 0.20f), 0.10f, 0.25f, FLinearColor(0.45f, 0.40f, 0.05f) },
		{ TEXT("Aluminyum"),       FLinearColor(0.82f, 0.85f, 0.88f), 0.85f, 0.25f, FLinearColor::Black },
		{ TEXT("Krom"),            FLinearColor(0.92f, 0.94f, 0.98f), 0.95f, 0.12f, FLinearColor::Black },
		{ TEXT("Elmas_Sac"),       FLinearColor(0.75f, 0.78f, 0.82f), 0.85f, 0.35f, FLinearColor::Black },
		{ TEXT("Paslanmaz"),       FLinearColor(0.78f, 0.80f, 0.84f), 0.80f, 0.30f, FLinearColor::Black },
		{ TEXT("Kepenk"),          FLinearColor(0.72f, 0.75f, 0.78f), 0.80f, 0.35f, FLinearColor::Black },
		{ TEXT("Sasi_Metal"),      FLinearColor(0.05f, 0.05f, 0.06f), 0.60f, 0.55f, FLinearColor::Black },
		{ TEXT("Siyah_Plastik"),   FLinearColor(0.03f, 0.03f, 0.035f),0.00f, 0.70f, FLinearColor::Black },
		{ TEXT("Lastik"),          FLinearColor(0.035f,0.035f,0.04f), 0.00f, 0.88f, FLinearColor::Black },
		{ TEXT("Jant"),            FLinearColor(0.85f, 0.86f, 0.88f), 0.85f, 0.25f, FLinearColor::Black },
		{ TEXT("Cam"),             FLinearColor(0.03f, 0.06f, 0.10f), 0.20f, 0.08f, FLinearColor::Black },
		{ TEXT("Far"),             FLinearColor(1.00f, 0.95f, 0.85f), 0.00f, 0.10f, FLinearColor(2.5f, 2.3f, 1.9f) },
		{ TEXT("Stop"),            FLinearColor(0.90f, 0.02f, 0.02f), 0.00f, 0.20f, FLinearColor(2.0f, 0.05f, 0.05f) },
		{ TEXT("Sinyal"),          FLinearColor(1.00f, 0.45f, 0.02f), 0.00f, 0.20f, FLinearColor(1.5f, 0.6f, 0.04f) },
		{ TEXT("Tepe_Kirmizi"),    FLinearColor(1.00f, 0.02f, 0.02f), 0.00f, 0.10f, FLinearColor(3.5f, 0.05f, 0.05f) },
		{ TEXT("Tepe_Mavi"),       FLinearColor(0.05f, 0.20f, 1.00f), 0.00f, 0.10f, FLinearColor(0.15f, 0.65f, 3.5f) },
		{ TEXT("Yangin_Hortumu"),  FLinearColor(0.92f, 0.75f, 0.15f), 0.00f, 0.60f, FLinearColor::Black },
		{ TEXT("Emme_Hortumu"),    FLinearColor(0.06f, 0.06f, 0.07f), 0.20f, 0.70f, FLinearColor::Black },
		{ TEXT("Gosterge"),        FLinearColor(0.90f, 0.90f, 0.88f), 0.00f, 0.40f, FLinearColor(0.2f, 0.2f, 0.2f) }
	};

	for (UStaticMeshComponent* Mesh : MeshComps)
	{
		if (!Mesh || !Mesh->GetStaticMesh()) continue;
		const TArray<FName> SlotNames = Mesh->GetMaterialSlotNames();
		for (int32 i = 0; i < SlotNames.Num(); ++i)
		{
			const FString SlotStr = SlotNames[i].ToString();
			UMaterialInterface* Existing = Mesh->GetMaterial(i);
			for (const FTruckMatSpec& Spec : Specs)
			{
				if (SlotStr.Contains(Spec.Key, ESearchCase::IgnoreCase))
				{
					// BasicShapeMaterial Color/BaseColor/Roughness parametrelerini %100 destekler (beyaz kalmaz!)
					UMaterialInterface* SourceMat = BaseMat ? BaseMat : Existing;
					if (SourceMat)
					{
						if (UMaterialInstanceDynamic* DMI = UMaterialInstanceDynamic::Create(SourceMat, this))
						{
							DMI->SetVectorParameterValue(FName(TEXT("Color")), Spec.Color);
							DMI->SetVectorParameterValue(FName(TEXT("BaseColor")), Spec.Color);
							DMI->SetScalarParameterValue(FName(TEXT("Metallic")), Spec.Metallic);
							DMI->SetScalarParameterValue(FName(TEXT("Roughness")), Spec.Roughness);
							DMI->SetVectorParameterValue(FName(TEXT("EmissiveColor")), Spec.Emissive);
							Mesh->SetMaterial(i, DMI);
						}
					}
					break;
				}
			}
		}
	}
}

void AFireTruckVehicle::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AFireTruckVehicle::ToggleCameraView()
{
	bIsHoodCamActive = !bIsHoodCamActive;

	if (FollowCamera && HoodCamera)
	{
		FollowCamera->SetActive(!bIsHoodCamActive);
		HoodCamera->SetActive(bIsHoodCamActive);
	}

	if (GEngine)
	{
		const FString CamName = bIsHoodCamActive ?
			TEXT("🎥 [ÖN KOKPİT / SÜRÜCÜ GÖRÜNÜMÜ] - Ön camdan yolu ve kaputu izleyin (C: Dış Takip)") :
			TEXT("🎥 [DIŞ TAKİP GÖRÜNÜMÜ] - Yüksek açılı dış kamera (C: Ön Kokpit)");
		GEngine->AddOnScreenDebugMessage(45, 3.0f, FColor::Cyan, CamName);
	}
}

void AFireTruckVehicle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 1. Siren Flaşör Efekti (Dönüşümlü Kırmızı / Mavi Çakar Işık)
	if (bSirensActive)
	{
		SirenFlashTimer += DeltaTime * 6.0f;
		const bool bRedPhase = FMath::Fmod(SirenFlashTimer, 2.0f) < 1.0f;

		if (SirenLightRed) SirenLightRed->SetIntensity(bRedPhase ? 42.0f : 3.0f);
		if (SirenLightBlue) SirenLightBlue->SetIntensity(bRedPhase ? 3.0f : 42.0f);
	}
	else
	{
		if (SirenLightRed) SirenLightRed->SetIntensity(0.0f);
		if (SirenLightBlue) SirenLightBlue->SetIntensity(0.0f);
	}

	// 1b. Dizel Motor Sesi (Sürüş sırasında hıza göre devir/pitch modülasyonu)
	if (EngineAudio)
	{
		if (bIsDriven)
		{
			const float SpeedRatio = FMath::Clamp(GetSpeedKmH() / 60.0f, 0.0f, 1.0f);
			EngineAudio->SetVolumeMultiplier(FMath::Lerp(0.38f, 0.72f, SpeedRatio) * UFireAudioHelper::GetEffectiveVolume());
			EngineAudio->SetPitchMultiplier(FMath::Lerp(0.85f, 1.55f, SpeedRatio));
			if (!EngineAudio->IsPlaying())
			{
				EngineAudio->Play();
			}
		}
		else if (EngineAudio->IsPlaying())
		{
			EngineAudio->Stop();
		}
	}

	// 2. Sürüş Fizik ve Hareketi
	if (bIsDriven)
	{
		// Giriş/Çıkış bekleme süresini güncelle
		if (EntryExitCooldown > 0.0f)
		{
			EntryExitCooldown -= DeltaTime;
		}

		APlayerController* PC = Cast<APlayerController>(GetController());
		if (bAutoPilotDriving)
		{
			ThrottleInput = FMath::Clamp(AutoThrottle, -1.0f, 1.0f);
			SteeringInput = FMath::Clamp(AutoSteering, -1.0f, 1.0f);
		}
		else if (PC)
		{
			ThrottleInput = 0.0f;
			SteeringInput = 0.0f;

			// Gaz: SADECE W ve Yukarı Ok (İleri)
			if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) ThrottleInput += 1.0f;
			// Fren / Geri Vites: SADECE S ve Aşağı Ok (Geri / Fren)
			if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) ThrottleInput -= 1.0f;

			// Direksiyon Sola Dönüş: SADECE A ve Sol Ok
			if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) SteeringInput -= 1.0f;
			// Direksiyon Sağa Dönüş: SADECE D ve Sağ Ok
			if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) SteeringInput += 1.0f;

			// Kamera Değiştir: C tuşu
			if (PC->WasInputKeyJustPressed(EKeys::C))
			{
				ToggleCameraView();
			}

			// Araçtan İnme: E, Q veya F tuşları (Bekleme süresi bittiğinde)
			if (EntryExitCooldown <= 0.0f)
			{
				if (PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::Q) || PC->WasInputKeyJustPressed(EKeys::F))
				{
					ExitVehicle();
					return;
				}
			}

			// Görev Panelini Aç / Kapa: TAB tuşu
			if (PC->WasInputKeyJustPressed(EKeys::Tab))
			{
				if (AFireSimulationHUD* HUD = Cast<AFireSimulationHUD>(PC->GetHUD()))
				{
					HUD->ToggleMissionPanel();
				}
			}

			// Siren Aç/Kapa: H tuşu
			if (PC->WasInputKeyJustPressed(EKeys::H))
			{
				ToggleSirens();
			}
		}

		// Anında hissedilen doğrusal hızlanma ve frenleme (Sadece W/S ile)
		const float TargetSpeed = (ThrottleInput > 0.0f) ? MaxForwardSpeed : ((ThrottleInput < 0.0f) ? MaxReverseSpeed : 0.0f);
		const float AccelRate = (ThrottleInput != 0.0f) ? AccelerationRate : DecelerationRate;
		CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, TargetSpeed, DeltaTime, AccelRate);

		// Direksiyon Dönüşü:
		// A tuşu: Sola dön (-Yaw)
		// D tuşu: Sağa dön (+Yaw)
		// Geri vitesteyken doğal araç fiziği gibi yönlendirilir
		const float SpeedRatio = FMath::Clamp(FMath::Abs(CurrentSpeed) / 350.0f, 0.40f, 1.0f);
		const float SteeringSign = (CurrentSpeed < -15.0f) ? -1.0f : 1.0f;
		const float YawDelta = SteeringInput * TurnRate * SpeedRatio * SteeringSign * DeltaTime;

		if (FMath::Abs(YawDelta) > 0.0001f)
		{
			AddActorWorldRotation(FRotator(0.0f, YawDelta, 0.0f), false);
		}

		// İlerlemeyi uygula (SADECE W ve S tuşları ile hızlanan yön boyunca)
		if (FMath::Abs(CurrentSpeed) > 1.0f)
		{
			const FVector ForwardDir = GetActorForwardVector();
			const FVector MoveDelta = ForwardDir * (CurrentSpeed * DeltaTime);
			FHitResult HitResult;
			AddActorWorldOffset(MoveDelta, true, &HitResult);

			if (HitResult.bBlockingHit)
			{
				// Penetrasyon kontrolü: Eğer bir yere sıkışmışsa dışarı it
				if (HitResult.bStartPenetrating)
				{
					AddActorWorldOffset(HitResult.Normal * (HitResult.PenetrationDepth + 3.0f), false);
				}

				// Duvara dik (kafa kafaya) çarpma testi
				const float ImpactDot = FVector::DotProduct(ForwardDir, -HitResult.Normal);

				if (ImpactDot > 0.85f && CurrentSpeed > 0.0f)
				{
					// İleri giderken kafa kafaya dik duvara çarptı -> dur
					CurrentSpeed = 0.0f;
				}
				else if (ImpactDot < -0.85f && CurrentSpeed < 0.0f)
				{
					// Geri giderken dik duvara çarptı -> dur
					CurrentSpeed = 0.0f;
				}
				else
				{
					// Açılı çarpma veya duvara sürtünme: Duvar yüzeyi boyunca pürüzsüzce kay (Wall Slide)
					const FVector SlideVector = FVector::VectorPlaneProject(MoveDelta, HitResult.Normal);
					FHitResult SlideHit;
					AddActorWorldOffset(SlideVector * (1.0f - HitResult.Time), true, &SlideHit);
					// Sürtünmeden dolayı hızı hafifçe kes ama ASLA sıfırlama!
					CurrentSpeed *= 0.94f;
				}
			}
		}

		// Zemin Takibi: Yolun eğimini veya rampaları pürüzsüzce takip et
		FHitResult GroundHit;
		const FVector TraceStart = GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);
		const FVector TraceEnd = GetActorLocation() - FVector(0.0f, 0.0f, 250.0f);
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(this);
		if (AttachedUserTruck) QueryParams.AddIgnoredActor(AttachedUserTruck);

		if (GetWorld()->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_WorldStatic, QueryParams))
		{
			const float TargetZ = GroundHit.ImpactPoint.Z + CalculatedBoxZ + 4.0f;
			FVector Loc = GetActorLocation();
			Loc.Z = FMath::FInterpTo(Loc.Z, TargetZ, DeltaTime, 14.0f);
			SetActorLocation(Loc, false);
		}

		// 3. Eve Yakınlık ve Ses Geçişi Kontrolü:
		const float DistToHouse = FVector::Dist2D(GetActorLocation(), TargetHouseLocation);
		float ProximityFactor = 0.0f;
		if (DistToHouse < 2500.0f)
		{
			ProximityFactor = FMath::Clamp((2500.0f - DistToHouse) / 1700.0f, 0.0f, 1.0f);
		}
		UpdateProximitySounds(ProximityFactor);
	}
}

void AFireTruckVehicle::EnterVehicle(AFirefighterCharacter* Driver)
{
	if (!Driver || bIsDriven)
	{
		return;
	}

	CurrentDriver = Driver;
	bIsDriven = true;
	CurrentSpeed = 0.0f;
	EntryExitCooldown = 0.8f;
	Driver->VehicleInteractCooldown = 0.8f;

	// Sürücüyü aracın içine yerleştir, yürüme hareketini durdur, gizle ve çarpışmasını kapat
	if (Driver->GetCharacterMovement())
	{
		Driver->GetCharacterMovement()->DisableMovement();
		Driver->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}
	Driver->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Driver->SetActorRelativeLocation(FVector(100.0f, -40.0f, 40.0f));
	Driver->SetActorHiddenInGame(true);
	Driver->SetActorEnableCollision(false);

	// Varsayılan olarak Dış Takip kamerasını temiz aç
	bIsHoodCamActive = false;
	if (FollowCamera) FollowCamera->SetActive(true);
	if (HoodCamera) HoodCamera->SetActive(false);

	// Kontrolü itfaiye aracına geçir ve kamera açısını aracın burnuna tam hizala
	APlayerController* PC = Cast<APlayerController>(Driver->GetController());
	if (PC)
	{
		PC->SetControlRotation(GetActorRotation());
		PC->Possess(this);
	}

	// 1. Sadece itfaiye sesi çalsın
	bSirensActive = true;
	if (SirenAudio)
	{
		if (!SirenAudio->Sound)
		{
			SirenAudio->SetSound(UFireAudioHelper::GetFireTruckSirenSound());
		}
		SirenAudio->SetVolumeMultiplier(1.0f * UFireAudioHelper::GetEffectiveVolume());
		if (!SirenAudio->IsPlaying())
		{
			SirenAudio->Play();
		}
	}

	// 2. Diğer tüm sesleri sustur (eve yaklaşana kadar sadece itfaiye sesi duyulsun)
	UpdateProximitySounds(0.0f);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(40, 6.0f, FColor::Emerald,
			TEXT("🚒 [İTFAİYE ARACINA BİNİLDİ] W: İleri | S: Fren/Geri | A: Sola Dön | D: Sağa Dön | C: Kamera | E: İn"));
	}

	OnDriverEntered.Broadcast(Driver);
}

void AFireTruckVehicle::ExitVehicle()
{
	if (!CurrentDriver)
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	AFirefighterCharacter* ExitingDriver = CurrentDriver;

	EntryExitCooldown = 1.0f;
	ExitingDriver->VehicleInteractCooldown = 1.2f;

	// İtfaiyeciyi sürücü kapısının dışına zemine tam hizalı ve güvenli boşluğa indir (asla sıkışmaz, zıplamadan yürür!)
	ExitingDriver->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	const float SafeSideOffset = (BoxCollision ? BoxCollision->GetScaledBoxExtent().Y : 120.0f) + 155.0f;
	FVector CandidateXY = GetActorLocation() + GetActorRightVector() * -SafeSideOffset;
	FVector ExitLoc = CandidateXY + FVector(0.0f, 0.0f, 30.0f);

	if (GetWorld())
	{
		FCollisionQueryParams ExitParams;
		ExitParams.AddIgnoredActor(this);
		ExitParams.AddIgnoredActor(ExitingDriver);
		if (AttachedUserTruck) ExitParams.AddIgnoredActor(AttachedUserTruck);

		FHitResult GroundHit;
		const FVector GStart = CandidateXY + FVector(0.0f, 0.0f, 180.0f);
		const FVector GEnd = CandidateXY - FVector(0.0f, 0.0f, 380.0f);
		if (GetWorld()->LineTraceSingleByChannel(GroundHit, GStart, GEnd, ECC_WorldStatic, ExitParams))
		{
			// Kapsül yarı yüksekliği (96 cm) + 8 cm temiz pay -> zemine gömülme ve zıplama zorunluluğu SIFIR!
			ExitLoc = FVector(CandidateXY.X, CandidateXY.Y, GroundHit.ImpactPoint.Z + 104.0f);
		}
		else
		{
			// Sol tarafta zemin bulunamazsa sağ kapıyı dene
			const FVector RightXY = GetActorLocation() + GetActorRightVector() * SafeSideOffset;
			if (GetWorld()->LineTraceSingleByChannel(GroundHit, RightXY + FVector(0.0f, 0.0f, 180.0f), RightXY - FVector(0.0f, 0.0f, 380.0f), ECC_WorldStatic, ExitParams))
			{
				ExitLoc = FVector(RightXY.X, RightXY.Y, GroundHit.ImpactPoint.Z + 104.0f);
			}
			else
			{
				ExitLoc.Z = GetActorLocation().Z + 40.0f;
			}
		}
	}

	ExitingDriver->SetActorLocation(ExitLoc, false, nullptr, ETeleportType::TeleportPhysics);
	ExitingDriver->SetActorRotation(FRotator(0.0f, GetActorRotation().Yaw, 0.0f));
	ExitingDriver->SetActorHiddenInGame(false);
	ExitingDriver->SetActorEnableCollision(true);

	if (ExitingDriver->GetCharacterMovement())
	{
		ExitingDriver->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		ExitingDriver->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		ExitingDriver->GetCharacterMovement()->UpdateFloorFromAdjustment();
	}

	// Kontrolü önce araçtan ayırıp ardından kesin olarak itfaiyeciye devret
	if (PC)
	{
		PC->UnPossess();
		PC->Possess(ExitingDriver);
	}

	bIsDriven = false;
	CurrentSpeed = 0.0f;
	CurrentDriver = nullptr;

	// Araçtan inildiğinde diğer sesleri normale döndür
	UpdateProximitySounds(1.0f);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(41, 6.0f, FColor::Cyan,
			TEXT("🚶 [ARAÇTAN İNİLDİ] Olay yerine ulaşıldı! Binaya müdahale edin."));
	}

	OnDriverExited.Broadcast(ExitingDriver);
}

void AFireTruckVehicle::UpdateProximitySounds(float ProximityFactor)
{
	const float Master = UFireAudioHelper::GetEffectiveVolume();

	// 1. Sahnedeki tüm AFireActor yangın seslerini ayarla
	for (TActorIterator<AFireActor> FireIt(GetWorld()); FireIt; ++FireIt)
	{
		if (FireIt->FireAudio)
		{
			FireIt->FireAudio->SetVolumeMultiplier(ProximityFactor * Master);
		}
		if (FireIt->SizzleAudio)
		{
			FireIt->SizzleAudio->SetVolumeMultiplier(ProximityFactor * Master);
		}
	}

	// 2. Sahnedeki diğer tüm ses bileşenlerini ayarla (kendi SirenAudio'muz hariç)
	for (TActorIterator<AActor> ActIt(GetWorld()); ActIt; ++ActIt)
	{
		AActor* Act = *ActIt;
		if (Act == this) continue;

		TArray<UAudioComponent*> AudioComps;
		Act->GetComponents<UAudioComponent>(AudioComps);
		for (UAudioComponent* Comp : AudioComps)
		{
			if (Comp && Comp != SirenAudio)
			{
				Comp->SetVolumeMultiplier(ProximityFactor * Master);
			}
		}
	}
}

void AFireTruckVehicle::ToggleSirens()
{
	bSirensActive = !bSirensActive;

	if (SirenAudio)
	{
		if (bSirensActive)
		{
			SirenAudio->Play();
		}
		else
		{
			SirenAudio->Stop();
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(42, 2.5f, bSirensActive ? FColor::Cyan : FColor::Yellow,
			bSirensActive ? TEXT("🚨 [SİRENLER AÇILDI]") : TEXT("🔇 [SİRENLER SUSTURULDU]"));
	}
}

void AFireTruckVehicle::DeployHose(AFirefighterCharacter* Firefighter)
{
	if (!Firefighter) return;

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(43, 6.0f, FColor::Emerald,
			TEXT("🧯 [YÜKSEK BASINÇLI YANGIN HORTUMU DEVREDE] Araçtan sürekli su beslemesi sağlandı! Yangınları söndürmeye başlayın!"));
	}
}

