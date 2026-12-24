// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireTruckVehicle.h"
#include "FirefighterCharacter.h"
#include "FireExtinguisher.h"
#include "FireAudioHelper.h"
#include "FireActor.h"
#include "FireGearLockerActor.h"
#include "FireMissionManager.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SplineMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/AudioComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "FireSimulationHUD.h"
#include "FireHintSubsystem.h"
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

	// 6b. Arka Fren Lambaları & Dizel Egzoz Dumanı (Aşama 4)
	BrakeLightLeft = CreateDefaultSubobject<UPointLightComponent>(TEXT("BrakeLightLeft"));
	BrakeLightLeft->SetupAttachment(RootComponent);
	BrakeLightLeft->SetRelativeLocation(FVector(-325.0f, -88.0f, -20.0f));
	BrakeLightLeft->SetLightColor(FLinearColor(1.0f, 0.05f, 0.03f));
	BrakeLightLeft->IntensityUnits = ELightUnits::Candelas;
	BrakeLightLeft->Intensity = 0.0f;
	BrakeLightLeft->AttenuationRadius = 420.0f;
	BrakeLightLeft->SetCastShadows(false);

	BrakeLightRight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BrakeLightRight"));
	BrakeLightRight->SetupAttachment(RootComponent);
	BrakeLightRight->SetRelativeLocation(FVector(-325.0f, 88.0f, -20.0f));
	BrakeLightRight->SetLightColor(FLinearColor(1.0f, 0.05f, 0.03f));
	BrakeLightRight->IntensityUnits = ELightUnits::Candelas;
	BrakeLightRight->Intensity = 0.0f;
	BrakeLightRight->AttenuationRadius = 420.0f;
	BrakeLightRight->SetCastShadows(false);

	ExhaustSmokeNiagara = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ExhaustSmokeNiagara"));
	ExhaustSmokeNiagara->SetupAttachment(RootComponent);
	ExhaustSmokeNiagara->SetRelativeLocation(FVector(-285.0f, -92.0f, -52.0f));
	ExhaustSmokeNiagara->SetRelativeScale3D(FVector(0.22f));
	ExhaustSmokeNiagara->bAutoActivate = false;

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

			// Araç haritadaki yönünde durur, garaj kapısından düz çıkar (olay yerine çapraz bakınca kapı kasasına takılıyordu)
			const FRotator VehicleAlignedRot(0.0f, GetActorRotation().Yaw, 0.0f);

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

	// 3. Gercekci_itfaye aracının eksik/boş materyal slotlarını PBR renk/emissive ile onar + Egzoz & Hidrant görsellerini başlat
	ApplyRealisticTruckMaterials();
	InitializeHydrantSupplyVisuals();

	if (ExhaustSmokeNiagara)
	{
		ExhaustSmokeNiagara->DeactivateImmediate();
		ExhaustSmokeNiagara->SetAsset(nullptr);
		ExhaustSmokeNiagara->SetVisibility(false);
		ExhaustSmokeNiagara->SetHiddenInGame(true);
	}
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
							if (SlotStr.Contains(TEXT("Stop"), ESearchCase::IgnoreCase))
							{
								BrakeLightDMIs.Add(DMI);
							}
							else if (SlotStr.Contains(TEXT("Sinyal"), ESearchCase::IgnoreCase))
							{
								TurnSignalDMIs.Add(DMI);
							}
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
			EngineAudio->SetVolumeMultiplier(FMath::Lerp(0.28f, 0.50f, SpeedRatio) * UFireAudioHelper::GetEffectiveVolume());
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

	// 1c. Siren sesi
	UpdateSirenSound(DeltaTime);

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

			// Araçtan İnme: V tuşu (Bekleme süresi bittiğinde)
			if (EntryExitCooldown <= 0.0f)
			{
				if (PC->WasInputKeyJustPressed(EKeys::V))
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

		// Tank doluluğuna bağlı ağırlık fiziği: Dolu 2.45 ton su+köpük tankı ivmelenmeyi hafif azaltır, fren mesafesini uzatır!
		const float LoadFactor = GetTankLoadFactor();
		const float WeightAccelScale = FMath::Lerp(1.06f, 0.84f, LoadFactor);
		const float WeightBrakeScale = FMath::Lerp(1.08f, 0.72f, LoadFactor);

		bIsBraking = (CurrentSpeed > 35.0f && ThrottleInput < -0.1f) || (CurrentSpeed < -35.0f && ThrottleInput > 0.1f);
		const float TargetSpeed = (ThrottleInput > 0.0f) ? MaxForwardSpeed : ((ThrottleInput < 0.0f) ? MaxReverseSpeed : 0.0f);
		const float AccelRate = bIsBraking
			? (AccelerationRate * 1.15f * WeightBrakeScale)
			: ((ThrottleInput != 0.0f) ? (AccelerationRate * WeightAccelScale) : (DecelerationRate * WeightBrakeScale));
		PrevSpeed = CurrentSpeed;
		CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, TargetSpeed, DeltaTime, AccelRate);

		// Eğer sokak hidrantına bağlıyken araç hareket ettirilirse besleme hortumunu güvenle ayır
		if (bConnectedToHydrant && FMath::Abs(CurrentSpeed) > 40.0f)
		{
			DisconnectHydrantSupply(true);
		}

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

		// Zemin Takibi: Yolun eğimini, rampaları ve arazi normalini pürüzsüzce takip et
		float GroundSlopePitch = 0.0f;
		float GroundSlopeRoll = 0.0f;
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

			// Arazi yüzey eğimini araç lokal pitch/roll açısına çevir
			const FVector LocalNormal = GetActorTransform().InverseTransformVectorNoScale(GroundHit.ImpactNormal);
			GroundSlopePitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(-LocalNormal.X, LocalNormal.Z)), -16.0f, 16.0f);
			GroundSlopeRoll = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(LocalNormal.Y, LocalNormal.Z)), -12.0f, 12.0f);
		}

		// Süspansiyon ağırlık transferi (burun dalma / viraj yatması), fren & sinyal lambaları ve dizel egzoz
		UpdateSuspensionAndLights(DeltaTime, GroundSlopePitch, GroundSlopeRoll);
		UpdateGarageCamera(DeltaTime);

	}
	else
	{
		bIsBraking = false;
		UpdateSuspensionAndLights(DeltaTime, 0.0f, 0.0f);
	}

	// Sokak Hidrantı 3D Besleme Hortumu & Sürekli Su İkmali (Park halinde bağlıyken çalışır!)
	UpdateHydrantSupplyLine(DeltaTime);
}

void AFireTruckVehicle::UpdateGarageCamera(float DeltaTime)
{
	if (!CameraBoom || !GetWorld())
	{
		return;
	}
	if (OpenRoadCameraArm <= 0.0f)
	{
		OpenRoadCameraArm = CameraBoom->TargetArmLength;
		OpenRoadCameraHeight = CameraBoom->GetRelativeLocation().Z;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(TruckGarageCamera), false, this);
	if (AttachedUserTruck)
	{
		Params.AddIgnoredActor(AttachedUserTruck);
	}
	if (CurrentDriver)
	{
		Params.AddIgnoredActor(CurrentDriver);
	}

	float Height = OpenRoadCameraHeight;
	float Arm = OpenRoadCameraArm;
	float Pitch = -12.0f;
	const FVector Base = GetActorLocation() - GetActorForwardVector() * 150.0f;
	FHitResult Roof;
	if (GetWorld()->SweepSingleByChannel(Roof, Base + FVector(0.0f, 0.0f, 60.0f), Base + FVector(0.0f, 0.0f, 900.0f), FQuat::Identity,
		ECC_WorldStatic, FCollisionShape::MakeSphere(60.0f), Params) && Roof.GetActor() && Roof.GetActor()->IsA<AStaticMeshActor>())
	{
		Height = FMath::Min(Height, FMath::Max(120.0f, Roof.ImpactPoint.Z - GetActorLocation().Z - 70.0f));
		Pitch = 0.0f;
		const FVector Eye = GetActorLocation() + FVector(0.0f, 0.0f, Height);
		FHitResult Wall;
		if (GetWorld()->LineTraceSingleByChannel(Wall, Eye, Eye - GetActorForwardVector() * (Arm + 100.0f), ECC_WorldStatic, Params))
		{
			Arm = FMath::Clamp(static_cast<float>(Wall.Distance) - 120.0f, 350.0f, Arm);
		}
	}

	FVector Rel = CameraBoom->GetRelativeLocation();
	Rel.Z = FMath::FInterpTo(Rel.Z, Height, DeltaTime, 3.0f);
	CameraBoom->SetRelativeLocation(Rel);
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, Arm, DeltaTime, 3.0f);
	const FRotator Rot = CameraBoom->GetRelativeRotation();
	CameraBoom->SetRelativeRotation(FRotator(FMath::FInterpTo(Rot.Pitch, Pitch, DeltaTime, 3.0f), Rot.Yaw, Rot.Roll));
}

void AFireTruckVehicle::EnterVehicle(AFirefighterCharacter* Driver)
{
	if (!Driver || bIsDriven)
	{
		return;
	}

	// Her senaryoda itfaiye kıyafeti, SCBA ve kask giyilmeden araca binmeye izin verme!
	if (!Driver->bHasEquippedTurnoutGear && GetWorld())
	{
		bool bHasLocker = false;
		for (TActorIterator<AFireGearLockerActor> LIt(GetWorld()); LIt; ++LIt)
		{
			bHasLocker = true;
			break;
		}
		if (bHasLocker)
		{
			for (TActorIterator<AFireMissionManager> MIt(GetWorld()); MIt; ++MIt)
			{
				MIt->ShowHUDWarning(TEXT("ONCE ISTASYON DOLABINDAN [E] ILE ITFAIYE KIYAFETI, KASK VE SCBA GIYIN!"), 3.5f, FLinearColor(0.20f, 0.88f, 1.0f, 1.0f));
				break;
			}
			return;
		}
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

	// Siren binince değil, araç istasyondan çıkıp yola koyulunca açılır
	bSirenAutoStartPending = !bSirenManual && !bSirensActive;
	DriveStartLocation = GetActorLocation();

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(40, 6.0f, FColor::Emerald,
			TEXT("🚒 [İTFAİYE ARACINA BİNİLDİ] W: İleri | S: Fren/Geri | A: Sola Dön | D: Sağa Dön | C: Kamera | V: İn"));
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

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(41, 6.0f, FColor::Cyan,
			TEXT("🚶 [ARAÇTAN İNİLDİ] Olay yerine ulaşıldı! Binaya müdahale edin."));
	}

	OnDriverExited.Broadcast(ExitingDriver);
}

void AFireTruckVehicle::UpdateSirenSound(float DeltaTime)
{
	constexpr float SirenMaxVolume = 0.42f;

	if (bIsDriven && bSirenAutoStartPending
		&& FVector::Dist2D(GetActorLocation(), DriveStartLocation) > 1500.0f && GetSpeedKmH() > 12.0f)
	{
		bSirenAutoStartPending = false;
		bSirensActive = true;
	}

	// Ses yalnızca sürüşte çalar; olay yerine yaklaşınca kısılıp susar, ışıklar yanmaya devam eder
	float TargetGain = 0.0f;
	if (bIsDriven && bSirensActive)
	{
		const float DistToIncident = FVector::Dist2D(GetActorLocation(), TargetHouseLocation);
		const float Approach = bSirenManual ? 1.0f : FMath::Clamp((DistToIncident - 1800.0f) / 2600.0f, 0.0f, 1.0f);
		TargetGain = SirenMaxVolume * Approach;
	}
	SirenGain = FMath::FInterpTo(SirenGain, TargetGain, DeltaTime, 1.8f);

	if (!SirenAudio)
	{
		return;
	}
	if (SirenGain > 0.01f)
	{
		if (!SirenAudio->Sound)
		{
			SirenAudio->SetSound(UFireAudioHelper::GetFireTruckSirenSound());
		}
		SirenAudio->SetVolumeMultiplier(SirenGain * UFireAudioHelper::GetEffectiveVolume());
		if (!SirenAudio->IsPlaying())
		{
			SirenAudio->Play();
		}
	}
	else if (SirenAudio->IsPlaying())
	{
		SirenAudio->Stop();
	}
}

void AFireTruckVehicle::ToggleSirens()
{
	bSirensActive = !bSirensActive;
	bSirenManual = true;
	bSirenAutoStartPending = false;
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

float AFireTruckVehicle::GetTankLoadFactor() const
{
	const float MaxTotal = FMath::Max(1.0f, MaxWaterTankLiters + MaxFoamTankLiters);
	return FMath::Clamp((CurrentWaterTankLiters + CurrentFoamTankLiters) / MaxTotal, 0.0f, 1.0f);
}

void AFireTruckVehicle::UpdateSuspensionAndLights(float DeltaTime, float GroundPitch, float GroundRoll)
{
	const float LoadFactor = GetTankLoadFactor();
	const float LongAccel = (DeltaTime > SMALL_NUMBER) ? ((CurrentSpeed - PrevSpeed) / DeltaTime) : 0.0f;

	// 1. Yay-Sönümleyici Kabin Ağırlık Transferi (Dolu su tankı virajda daha fazla yana yatar & frende burun çöker!)
	const float DiveScale = FMath::Lerp(0.75f, 1.35f, LoadFactor);
	const float TargetDynamicPitch = FMath::Clamp(LongAccel * 0.0022f * DiveScale, -3.4f, 2.4f);
	const float SpeedTurnFactor = FMath::Clamp(FMath::Abs(CurrentSpeed) / 700.0f, 0.0f, 1.0f);
	const float TargetDynamicRoll = FMath::Clamp(-SteeringInput * SpeedTurnFactor * 3.8f * DiveScale, -4.5f, 4.5f);

	// Rölantide dizel motor mikro titreşimi
	const float TimeNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const float IdleVib = bIsDriven ? (FMath::Sin(TimeNow * 28.0f) * 0.08f) : 0.0f;

	CurrentChassisPitch = FMath::FInterpTo(CurrentChassisPitch, GroundPitch + TargetDynamicPitch + IdleVib, DeltaTime, 6.5f);
	CurrentChassisRoll = FMath::FInterpTo(CurrentChassisRoll, GroundRoll + TargetDynamicRoll, DeltaTime, 6.0f);

	if (TruckMesh)
	{
		// TruckMesh relative Yaw=-90 olduğundan lokal eksenlerde pitch/roll eşlemesi
		TruckMesh->SetRelativeRotation(FRotator(CurrentChassisRoll, -90.0f, -CurrentChassisPitch));
	}

	// 2. Fren (Stop) Lambaları
	const bool bBrakeLit = bIsBraking || (bIsDriven && FMath::Abs(CurrentSpeed) < 25.0f);
	const float BrakeIntensity = bBrakeLit ? 22.0f : 3.0f;
	if (BrakeLightLeft) BrakeLightLeft->SetIntensity(BrakeIntensity);
	if (BrakeLightRight) BrakeLightRight->SetIntensity(BrakeIntensity);

	const FLinearColor BrakeEmissive = bBrakeLit ? FLinearColor(5.5f, 0.08f, 0.05f) : FLinearColor(0.8f, 0.02f, 0.02f);
	for (UMaterialInstanceDynamic* DMI : BrakeLightDMIs)
	{
		if (DMI) DMI->SetVectorParameterValue(FName(TEXT("EmissiveColor")), BrakeEmissive);
	}

	// 3. Dönüş Sinyal Lambaları (Virajda veya park halindeyken dörtlü flaşör!)
	TurnSignalBlinkTimer += DeltaTime * 3.2f;
	const bool bBlinkOn = FMath::Fmod(TurnSignalBlinkTimer, 2.0f) < 1.0f;
	const bool bSignalsWantBlink = (!bIsDriven && bSirensActive) || (bIsDriven && FMath::Abs(SteeringInput) > 0.25f);
	const FLinearColor SigEmissive = (bSignalsWantBlink && bBlinkOn) ? FLinearColor(4.5f, 1.8f, 0.05f) : FLinearColor(0.25f, 0.10f, 0.01f);
	for (UMaterialInstanceDynamic* DMI : TurnSignalDMIs)
	{
		if (DMI) DMI->SetVectorParameterValue(FName(TEXT("EmissiveColor")), SigEmissive);
	}

	// 4. Dizel Egzoz Dumanı devre dışı
	if (ExhaustSmokeNiagara && ExhaustSmokeNiagara->IsActive())
	{
		ExhaustSmokeNiagara->DeactivateImmediate();
		ExhaustSmokeNiagara->SetVisibility(false);
	}
}

void AFireTruckVehicle::CyclePumpPressureStage()
{
	PumpPressureStage = (PumpPressureStage + 1) % 3;

	float TargetBar = 12.0f;
	float RangeVal = 1800.0f;
	float PowerVal = 220.0f;
	float DischargeVal = 18.0f;
	FString StageName = TEXT("STANDART (12 Bar)");

	if (PumpPressureStage == 0)
	{
		TargetBar = 8.0f;
		RangeVal = 1400.0f;
		PowerVal = 165.0f;
		DischargeVal = 12.5f;
		StageName = TEXT("EKONOMİK / TASARRUFLU (8 Bar)");
	}
	else if (PumpPressureStage == 2)
	{
		TargetBar = 16.0f;
		RangeVal = 2300.0f;
		PowerVal = 285.0f;
		DischargeVal = 24.5f;
		StageName = TEXT("YÜKSEK TAZYİK / MAKSİMUM (16 Bar)");
	}

	PumpPressureBar = TargetBar;

	// Bağlı tüm hortum söndürücülerine yeni pompa basıncını anında aktar
	if (GetWorld())
	{
		for (TActorIterator<AFireExtinguisher> It(GetWorld()); It; ++It)
		{
			if (It->bIsHoseConnectedToTruck && It->ConnectedTruck == this)
			{
				It->MaxPressureBar = TargetBar;
				It->SprayRange = RangeVal;
				It->ExtinguishPower = PowerVal;
				It->DischargeRate = DischargeVal;
			}
		}
	}

	if (USoundWave* ClickSnd = UFireAudioHelper::GetRadioStaticSound())
	{
		UGameplayStatics::PlaySoundAtLocation(this, ClickSnd, GetActorLocation(), 0.55f * UFireAudioHelper::GetEffectiveVolume(), 0.9f + PumpPressureStage * 0.2f);
	}

	if (GEngine)
	{
		UFireHintSubsystem::Show(this, 46, 3.2f, FColor::Cyan,
			FString::Printf(TEXT("⚙️ [ARAÇ POMPA PANELİ] Basınç Kademesi: %s"), *StageName));
	}
}

void AFireTruckVehicle::InitializeHydrantSupplyVisuals()
{
	UStaticMesh* HoseSegMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Models/SM_HoseSegment.SM_HoseSegment"));
	UMaterialInterface* HoseBaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Materials/M_FireHose_Canvas.M_FireHose_Canvas"));
	UMaterialInstanceDynamic* SupplyMat = HoseBaseMat ? UMaterialInstanceDynamic::Create(HoseBaseMat, this) : nullptr;
	if (SupplyMat)
	{
		// Besleme hortumu (suction/supply line) belirgin itfaiye turuncu-kırmızısı
		SupplyMat->SetVectorParameterValue(TEXT("HoseColor"), FLinearColor(0.88f, 0.22f, 0.04f, 1.0f));
		SupplyMat->SetScalarParameterValue(TEXT("Wetness"), 0.55f);
	}

	if (!HoseSegMesh)
	{
		return;
	}

	HydrantSupplySegments.Empty();
	for (int32 i = 0; i < NumHydrantSupplySegments; ++i)
	{
		USplineMeshComponent* Seg = NewObject<USplineMeshComponent>(this, *FString::Printf(TEXT("HydrantSupplySeg_%d"), i));
		if (!Seg) continue;
		Seg->SetMobility(EComponentMobility::Movable);
		Seg->SetStaticMesh(HoseSegMesh);
		Seg->SetForwardAxis(ESplineMeshAxis::X, false);
		Seg->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Seg->SetCastShadow(true);
		Seg->SetUsingAbsoluteLocation(true);
		Seg->SetUsingAbsoluteRotation(true);
		Seg->SetUsingAbsoluteScale(true);
		if (SupplyMat) Seg->SetMaterial(0, SupplyMat);
		Seg->SetupAttachment(RootComponent);
		Seg->RegisterComponent();
		Seg->SetVisibility(false);
		HydrantSupplySegments.Add(Seg);
	}
}

bool AFireTruckVehicle::ToggleHydrantSupplyConnection()
{
	if (bConnectedToHydrant)
	{
		DisconnectHydrantSupply(true);
		return false;
	}

	if (!GetWorld())
	{
		return false;
	}

	// En yakın sokak yangın hidrantını bul (< 18 metre)
	AActor* BestHydrant = nullptr;
	float BestDist = 1850.0f;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Cand = *It;
		if (!Cand || Cand == this || Cand->IsHidden()) continue;
#if WITH_EDITOR
		const FString Lbl = Cand->GetActorLabel();
#else
		const FString Lbl = Cand->GetName();
#endif
		if (Lbl.Contains(TEXT("Hydrant"), ESearchCase::IgnoreCase) || Lbl.Contains(TEXT("Hidrant"), ESearchCase::IgnoreCase))
		{
			const float D = FVector::Dist2D(GetActorLocation(), Cand->GetActorLocation());
			if (D < BestDist)
			{
				BestDist = D;
				BestHydrant = Cand;
			}
		}
	}

	if (!BestHydrant)
	{
		if (GEngine)
		{
			UFireHintSubsystem::Show(this, 47, 3.5f, FColor::Yellow,
				TEXT("🚒 [HİDRANT BULUNAMADI] İtfaiye aracını sokaktaki kırmızı yangın hidrantına 18m içine park edin!"));
		}
		return false;
	}

	bConnectedToHydrant = true;
	ConnectedHydrantActor = BestHydrant;
	if (USoundWave* Snd = UFireAudioHelper::GetFireSizzleSound())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Snd, BestHydrant->GetActorLocation(), 0.75f * UFireAudioHelper::GetEffectiveVolume(), 0.85f);
	}
	return true;
}

void AFireTruckVehicle::DisconnectHydrantSupply(bool bNotifyUser)
{
	if (!bConnectedToHydrant)
	{
		return;
	}
	bConnectedToHydrant = false;
	ConnectedHydrantActor.Reset();
	for (USplineMeshComponent* Seg : HydrantSupplySegments)
	{
		if (Seg) Seg->SetVisibility(false);
	}
}

void AFireTruckVehicle::UpdateHydrantSupplyLine(float DeltaTime)
{
	if (!bConnectedToHydrant)
	{
		return;
	}

	AActor* Hydrant = ConnectedHydrantActor.Get();
	if (!Hydrant || !GetWorld())
	{
		DisconnectHydrantSupply(false);
		return;
	}

	const FVector TruckIntake = GetActorLocation() + GetActorRotation().RotateVector(FVector(-120.0f, -125.0f, -10.0f));
	const FVector HydrantOutlet = Hydrant->GetActorLocation() + FVector(0.0f, 0.0f, 52.0f);
	if (FVector::Dist2D(TruckIntake, HydrantOutlet) > 2100.0f)
	{
		DisconnectHydrantSupply(true);
		return;
	}

	// Şehir şebekesinden sürekli yüksek debili su ikmali (+120 L/sn)
	CurrentWaterTankLiters = FMath::Min(MaxWaterTankLiters, CurrentWaterTankLiters + 120.0f * DeltaTime);
	for (TActorIterator<AFireExtinguisher> It(GetWorld()); It; ++It)
	{
		if (It->bIsHoseConnectedToTruck && It->ConnectedTruck == this)
		{
			It->CurrentCapacity = CurrentWaterTankLiters;
		}
	}

	// 6 segmentli kalın 3D besleme hortumunu hidranttan araca zemine oturarak çiz
	const int32 NumPts = HydrantSupplySegments.Num() + 1;
	TArray<FVector> Pts;
	Pts.Reserve(NumPts);
	FCollisionQueryParams QParams;
	QParams.AddIgnoredActor(this);
	QParams.AddIgnoredActor(Hydrant);

	for (int32 p = 0; p < NumPts; ++p)
	{
		const float A = static_cast<float>(p) / static_cast<float>(NumPts - 1);
		FVector Pt = FMath::Lerp(HydrantOutlet, TruckIntake, A);
		if (p > 0 && p < NumPts - 1)
		{
			FHitResult GHit;
			if (GetWorld()->LineTraceSingleByChannel(GHit, Pt + FVector(0, 0, 120.0f), Pt - FVector(0, 0, 260.0f), ECC_WorldStatic, QParams))
			{
				const float EndBlend = FMath::Clamp(FMath::Min(A, 1.0f - A) * 3.8f, 0.0f, 1.0f);
				Pt.Z = FMath::Lerp(Pt.Z, GHit.ImpactPoint.Z + 6.5f, EndBlend);
			}
		}
		Pts.Add(Pt);
	}

	for (int32 i = 0; i < HydrantSupplySegments.Num(); ++i)
	{
		USplineMeshComponent* Seg = HydrantSupplySegments[i];
		if (!Seg || i + 1 >= Pts.Num()) continue;
		const FVector P0 = Pts[i];
		const FVector P1 = Pts[i + 1];
		const FVector Tan0 = (i > 0) ? ((P1 - Pts[i - 1]) * 0.5f) : (P1 - P0);
		const FVector Tan1 = (i + 2 < Pts.Num()) ? ((Pts[i + 2] - P0) * 0.5f) : (P1 - P0);
		Seg->SetWorldLocation(FVector::ZeroVector);
		Seg->SetWorldRotation(FRotator::ZeroRotator);
		Seg->SetWorldScale3D(FVector::OneVector);
		Seg->SetStartAndEnd(P0, Tan0, P1, Tan1, false);
		Seg->SetStartScale(FVector2D(1.45f, 1.45f), false);
		Seg->SetEndScale(FVector2D(1.45f, 1.45f), true);
		Seg->SetVisibility(true);
	}
}


