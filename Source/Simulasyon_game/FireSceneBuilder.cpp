// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireSceneBuilder.h"
#include "SceneNames.h"
#include "FireActor.h"
#include "CivilianVictim.h"
#include "SmokeHazardVolume.h"
#include "EvacuationZone.h"
#include "FirefighterCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/AudioComponent.h"
#include "FireAudioHelper.h"
#include "EngineUtils.h"

AFireSceneBuilder::AFireSceneBuilder()
{
	PrimaryActorTick.bCanEverTick = true;
	bAutoBuildOnBeginPlay = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BuildingRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BuildingRoot"));
	BuildingRoot->SetupAttachment(RootComponent);

	OutsideStreetRoot = CreateDefaultSubobject<USceneComponent>(TEXT("OutsideStreetRoot"));
	OutsideStreetRoot->SetupAttachment(RootComponent);

	LivingRoomRoot = CreateDefaultSubobject<USceneComponent>(TEXT("LivingRoomRoot"));
	LivingRoomRoot->SetupAttachment(BuildingRoot);

	KitchenRoot = CreateDefaultSubobject<USceneComponent>(TEXT("KitchenRoot"));
	KitchenRoot->SetupAttachment(BuildingRoot);

	BedroomRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BedroomRoot"));
	BedroomRoot->SetupAttachment(BuildingRoot);

	BathroomRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BathroomRoot"));
	BathroomRoot->SetupAttachment(BuildingRoot);
}

void AFireSceneBuilder::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoBuildOnBeginPlay)
	{
		BuildFireRescueScene();
	}
}

void AFireSceneBuilder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Dışarıdaki itfaiye tepe lambaları (göz almayan dengeli çakar efekti)
	BeaconFlashTimer += DeltaTime * 6.0f;
	const float Flash1 = FMath::Sin(BeaconFlashTimer) > 0.0f ? 42.0f : 4.0f;
	const float Flash2 = FMath::Sin(BeaconFlashTimer) <= 0.0f ? 42.0f : 4.0f;

	for (int32 i = 0; i < EmergencyLights.Num(); ++i)
	{
		if (EmergencyLights[i])
		{
			EmergencyLights[i]->SetIntensity((i % 2 == 0) ? Flash1 : Flash2);
		}
	}
}

void AFireSceneBuilder::BuildFireRescueScene()
{
	// Sahne zaten seviye tasarımcısı tarafından yerleştirilmişse tekrar oluşturma
	if (GetWorld())
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (SceneNames::Get(*It).StartsWith(TEXT("Apt_")))
			{
				UE_LOG(LogTemp, Log, TEXT("FireSceneBuilder: Apartment actors already exist in level. Skipping procedural generation."));
				return;
			}
		}
	}

	BuildApartmentArchitecture();
	FurnishLivingRoom();
	FurnishKitchen();
	FurnishBedroom();
	FurnishBathroom();
	SpawnHazardsAndVictims();
	BuildOutsideEmergencyArea();

	// Oyuncuyu dışarıda, geniş ve engelsiz açık alanda başlat
	if (GetWorld())
	{
		// Hacimsel duman (Volumetric Fog) ayarları: fener ışığı dumanı delip geçsin, görüşü tıkamasın
		for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
		{
			if (UExponentialHeightFogComponent* FogComp = (*It)->GetComponent())
			{
				FogComp->SetVolumetricFog(true);
				FogComp->SetVolumetricFogScatteringDistribution(0.15f);
				FogComp->SetVolumetricFogExtinctionScale(1.5f);
				FogComp->SetFogDensity(0.035f);
				FogComp->SetVolumetricFogAlbedo(FColor(20, 20, 22));
			}
		}

		if (AFirefighterCharacter* Player = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
		{
			// Kapıya 300 cm mesafede, açık alanda, Z=160 seviyesinde (zemine pürüzsüz basacak şekilde)
			Player->SetActorLocationAndRotation(GetActorLocation() + FVector(-900.0f, 0.0f, 160.0f), FRotator(0.0f, 0.0f, 0.0f));
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(99, 10.0f, FColor::Cyan,
			TEXT("🏢 [SİMÜLASYON HAZIR] Ev içi aydınlatma, ferah tavan ve kamera açıları optimize edildi!\nİçeri girip yangınları söndürün ve kazazedeyi ambulans alanına ulaştırın!"));
	}
}

UStaticMeshComponent* AFireSceneBuilder::AddWallOrFloor(USceneComponent* Parent, const FVector& Loc, const FVector& Scale, UMaterialInterface* Mat)
{
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!CubeMesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Parent ? Parent : GetRootComponent());
	Comp->SetStaticMesh(CubeMesh);
	Comp->SetRelativeLocation(Loc);
	Comp->SetRelativeScale3D(Scale);

	// Karakterin kesinlikle içinden geçemeyeceği sağlam fizik çarpışması
	Comp->SetCollisionProfileName(TEXT("BlockAll"));
	Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Comp->SetCollisionObjectType(ECC_WorldStatic);
	Comp->SetCollisionResponseToAllChannels(ECR_Block);
	Comp->SetGenerateOverlapEvents(false);
	Comp->CanCharacterStepUpOn = ECB_No;

	if (Mat)
	{
		Comp->SetMaterial(0, Mat);
	}
	Comp->RegisterComponent();
	return Comp;
}

UStaticMeshComponent* AFireSceneBuilder::AddProp(USceneComponent* Parent, const FString& MeshPath, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bBlockPlayer)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath);
	if (!Mesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Parent ? Parent : GetRootComponent());
	Comp->SetStaticMesh(Mesh);
	Comp->SetRelativeLocation(Loc);
	Comp->SetRelativeRotation(Rot);
	Comp->SetRelativeScale3D(Scale);

	if (bBlockPlayer)
	{
		Comp->SetCollisionProfileName(TEXT("BlockAll"));
		Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Comp->SetCollisionObjectType(ECC_WorldStatic);
		Comp->SetCollisionResponseToAllChannels(ECR_Block);
	}
	else
	{
		Comp->SetCollisionProfileName(TEXT("NoCollision"));
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCollisionResponseToAllChannels(ECR_Ignore);
	}
	Comp->RegisterComponent();
	return Comp;
}

USceneComponent* AFireSceneBuilder::SpawnEmergencyVehicle(USceneComponent* Parent, const FVector& Loc, const FRotator& Rot, bool bIsAmbulance)
{
	// 1. Araç Hiyerarşik Kök Bileşeni (Tüm araç bileşenleri bu köke bağlı ve 0.85f ölçekte)
	USceneComponent* VehicleRoot = NewObject<USceneComponent>(this);
	VehicleRoot->SetupAttachment(Parent ? Parent : GetRootComponent());
	VehicleRoot->SetRelativeLocation(Loc);
	VehicleRoot->SetRelativeRotation(Rot);
	VehicleRoot->SetRelativeScale3D(FVector(0.85f, 0.85f, 0.85f));
	VehicleRoot->RegisterComponent();

	// 2. Araç Gövdesi
	UStaticMeshComponent* BodyComp = NewObject<UStaticMeshComponent>(this);
	BodyComp->SetupAttachment(VehicleRoot);
	UStaticMesh* BodyMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/body.body"));
	if (BodyMesh)
	{
		BodyComp->SetStaticMesh(BodyMesh);
		BodyComp->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
		BodyComp->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
		BodyComp->SetCollisionProfileName(TEXT("BlockAll"));
		BodyComp->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

		UMaterialInterface* BodyMat = LoadObject<UMaterialInterface>(nullptr,
			bIsAmbulance ? TEXT("/Game/FireSimulation/Environment/FBX/paintWhite.paintWhite")
			             : TEXT("/Game/FireSimulation/Environment/FBX/paintRed.paintRed"));
		if (BodyMat)
		{
			BodyComp->SetMaterial(0, BodyMat);
		}
	}
	BodyComp->RegisterComponent();

	// 3. Tekerlekler (4 ayrı özgün tekerlek modeli, aks yuvalarında ve jantlar dışa dönük)
	UStaticMesh* WheelFL = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/wheel_frontLeft.wheel_frontLeft"));
	UStaticMesh* WheelFR = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/wheel_frontRight.wheel_frontRight"));
	UStaticMesh* WheelBL = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/wheel_backLeft.wheel_backLeft"));
	UStaticMesh* WheelBR = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/wheel_backRight.wheel_backRight"));

	auto AttachWheel = [&](UStaticMesh* Mesh, const FVector& WheelLoc, const FRotator& WheelRot) {
		if (!Mesh) return;
		UStaticMeshComponent* WheelComp = NewObject<UStaticMeshComponent>(this);
		WheelComp->SetupAttachment(VehicleRoot);
		WheelComp->SetStaticMesh(Mesh);
		WheelComp->SetRelativeLocation(WheelLoc);
		WheelComp->SetRelativeRotation(WheelRot);
		WheelComp->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
		WheelComp->SetCollisionProfileName(TEXT("NoCollision"));
		WheelComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		WheelComp->SetCollisionResponseToAllChannels(ECR_Ignore);
		WheelComp->RegisterComponent();
	};

	// Ön aks X = 101, Arka aks X = -91, Sol Y = -54 (Rot: 0°), Sağ Y = 54 (Rot: 180° Yaw ile jantlar dışa bakar)
	// Z = 20.0f (VehicleRoot Z=10.0f ile birleştiğinde tekerlek merkezi Z=30.0f olur, 30cm yarıçap ile tabana tam Z=0'a basar!)
	AttachWheel(WheelFL ? WheelFL : WheelBL, FVector(101.0f, -54.0f, 20.0f), FRotator(0.0f, 0.0f, 0.0f));
	AttachWheel(WheelFR ? WheelFR : WheelBL, FVector(101.0f, 54.0f, 20.0f), FRotator(0.0f, 180.0f, 0.0f));
	AttachWheel(WheelBL, FVector(-91.0f, -54.0f, 20.0f), FRotator(0.0f, 0.0f, 0.0f));
	AttachWheel(WheelBR ? WheelBR : WheelBL, FVector(-91.0f, 54.0f, 20.0f), FRotator(0.0f, 180.0f, 0.0f));

	// 4. Tepe Acil Durum Çakar Işığı
	UPointLightComponent* Beacon = NewObject<UPointLightComponent>(this);
	Beacon->SetupAttachment(VehicleRoot);
	Beacon->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	Beacon->SetLightColor(bIsAmbulance ? FLinearColor(0.1f, 0.5f, 1.0f) : FLinearColor(1.0f, 0.05f, 0.05f));
	Beacon->IntensityUnits = ELightUnits::Candelas;
	Beacon->Intensity = 42.0f;
	Beacon->AttenuationRadius = 1100.0f;
	Beacon->RegisterComponent();
	EmergencyLights.Add(Beacon);

	// 5. Ambulans Acil Durum Siren Sesi
	if (bIsAmbulance)
	{
		UAudioComponent* SirenAudio = NewObject<UAudioComponent>(this);
		SirenAudio->SetupAttachment(VehicleRoot);
		SirenAudio->SetSound(UFireAudioHelper::GetAmbulanceSirenSound());
		SirenAudio->SetVolumeMultiplier(0.5f);
		SirenAudio->bAutoActivate = true;
		SirenAudio->RegisterComponent();
		SirenAudio->Play();
	}

	return VehicleRoot;
}

void AFireSceneBuilder::BuildApartmentArchitecture()
{
	UMaterialInterface* WoodMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/wood.wood"));
	UMaterialInterface* DarkMetal = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/metalDark.metalDark"));
	UMaterialInterface* PlasterMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/paintWhite.paintWhite"));
	UMaterialInterface* TileMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/Engine_MI_Shaders/MI_Shader_BaseTileEx.MI_Shader_BaseTileEx"));
	if (!TileMat) TileMat = PlasterMat ? PlasterMat : DarkMetal;
	if (!PlasterMat) PlasterMat = DarkMetal;

	// 1. Geniş Daire Tabanı (20m x 18m, Sıcak Ahşap Parke Zemin)
	AddWallOrFloor(BuildingRoot, FVector(400.0f, 0.0f, -10.0f), FVector(20.0f, 18.0f, 0.2f), WoodMat);

	// 2. Dış Çevre Duvarları (Taban Z = 0.0f, Yükseklik = 400cm, 40cm Sağlam Kalınlık - Karakter Asla Geçemez)
	// Arka Duvar (Doğu, X = 1400 - Yatak Odası ve Banyo Arkası)
	AddWallOrFloor(BuildingRoot, FVector(1400.0f, 400.0f, 200.0f), FVector(0.4f, 10.0f, 4.0f), PlasterMat); // Yatak odası açık renk sıva
	AddWallOrFloor(BuildingRoot, FVector(1400.0f, -500.0f, 200.0f), FVector(0.4f, 8.0f, 4.0f), TileMat);    // Banyo arka seramik fayans

	// Kuzey Duvarı (Y = 900 - Mutfak ve Yatak Odası)
	AddWallOrFloor(BuildingRoot, FVector(-125.0f, 900.0f, 200.0f), FVector(9.5f, 0.4f, 4.0f), TileMat);    // Mutfak seramik fayans duvarı
	AddWallOrFloor(BuildingRoot, FVector(875.0f, 900.0f, 200.0f), FVector(10.5f, 0.4f, 4.0f), PlasterMat); // Yatak odası açık renk sıva

	// Güney Duvarı (Y = -900 - Salon ve Banyo)
	AddWallOrFloor(BuildingRoot, FVector(-125.0f, -900.0f, 200.0f), FVector(9.5f, 0.4f, 4.0f), PlasterMat); // Salon açık renk sıva duvarı
	AddWallOrFloor(BuildingRoot, FVector(875.0f, -900.0f, 200.0f), FVector(10.5f, 0.4f, 4.0f), TileMat);    // Banyo seramik fayans duvarı

	// Ön Duvar (Batı, X = -600) - Geniş, ferah giriş kapısı (Dış cephe koyu dayanıklı kaplama)
	AddWallOrFloor(BuildingRoot, FVector(-600.0f, 520.0f, 200.0f), FVector(0.4f, 7.6f, 4.0f), DarkMetal);
	AddWallOrFloor(BuildingRoot, FVector(-600.0f, -520.0f, 200.0f), FVector(0.4f, 7.6f, 4.0f), DarkMetal);
	AddWallOrFloor(BuildingRoot, FVector(-600.0f, 0.0f, 325.0f), FVector(0.4f, 2.8f, 1.5f), DarkMetal); // Kapı üstü kirişi (Altı 250cm açık)

	// Giriş Kapısı Kasası (Gerçek insan boyutu: 2.12m boy, 1.25m en)
	AddProp(BuildingRoot, TEXT("/Game/FireSimulation/Environment/FBX/doorwayOpen.doorwayOpen"),
		FVector(-600.0f, 0.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.21f, 0.26f, 0.21f), false);

	// 3. İç Bölme Duvarları:
	// A. Ana Orta Bölme Duvarı (Salon/Mutfak ile Yatak Odası/Banyo arası, X = 350 - Açık renk sıva)
	AddWallOrFloor(BuildingRoot, FVector(350.0f, 520.0f, 200.0f), FVector(0.4f, 7.6f, 4.0f), PlasterMat);
	AddWallOrFloor(BuildingRoot, FVector(350.0f, -520.0f, 200.0f), FVector(0.4f, 7.6f, 4.0f), PlasterMat);
	AddWallOrFloor(BuildingRoot, FVector(350.0f, 0.0f, 325.0f), FVector(0.4f, 2.8f, 1.5f), PlasterMat);

	// Orta Koridor Geçiş Kapısı Kasası
	AddProp(BuildingRoot, TEXT("/Game/FireSimulation/Environment/FBX/doorwayOpen.doorwayOpen"),
		FVector(350.0f, 0.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.21f, 0.26f, 0.21f), false);

	// B. Mutfak ile Oturma Odası Arası Bölme Duvarı (Y = 100, Batı Tarafı, X: -600 .. 0)
	AddWallOrFloor(BuildingRoot, FVector(-300.0f, 100.0f, 200.0f), FVector(6.0f, 0.4f, 4.0f), PlasterMat);

	// C. Yatak Odası ile Banyo Arası Bölme Duvarı (Y = -100, Doğu Tarafı, X: 650 .. 1400 - Banyo Seramik Fayans)
	AddWallOrFloor(BuildingRoot, FVector(1025.0f, -100.0f, 200.0f), FVector(7.5f, 0.4f, 4.0f), TileMat);

	// 4. Tavan Plakası (Z = 400.0f - Ferah Beyaz Tavan Sıvası)
	AddWallOrFloor(BuildingRoot, FVector(400.0f, 0.0f, 400.0f), FVector(20.0f, 18.0f, 0.4f), PlasterMat);

	// 5. Giriş Antresi Tavan Aydınlatması
	UPointLightComponent* EntryLight = NewObject<UPointLightComponent>(this);
	EntryLight->SetupAttachment(BuildingRoot);
	EntryLight->SetRelativeLocation(FVector(-450.0f, 0.0f, 330.0f));
	EntryLight->IntensityUnits = ELightUnits::Candelas;
	EntryLight->Intensity = 42.0f;
	EntryLight->AttenuationRadius = 1100.0f;
	EntryLight->SetLightColor(FLinearColor(0.95f, 0.95f, 1.0f));
	EntryLight->SetCastShadows(false);
	EntryLight->RegisterComponent();

	// 6. Merkezi Koridor Tavan Aydınlatması
	UPointLightComponent* HallwayLight = NewObject<UPointLightComponent>(this);
	HallwayLight->SetupAttachment(BuildingRoot);
	HallwayLight->SetRelativeLocation(FVector(350.0f, 0.0f, 330.0f));
	HallwayLight->IntensityUnits = ELightUnits::Candelas;
	HallwayLight->Intensity = 48.0f;
	HallwayLight->AttenuationRadius = 1100.0f;
	HallwayLight->SetLightColor(FLinearColor(1.0f, 0.95f, 0.85f));
	HallwayLight->SetCastShadows(false);
	HallwayLight->RegisterComponent();
}

void AFireSceneBuilder::FurnishLivingRoom()
{
	// ================= 1. OTURMA ODASI (X: -600 .. 350, Y: -900 .. 100) =================
	UPointLightComponent* LivingLight = NewObject<UPointLightComponent>(this);
	LivingLight->SetupAttachment(LivingRoomRoot);
	LivingLight->SetRelativeLocation(FVector(-200.0f, -500.0f, 330.0f));
	LivingLight->IntensityUnits = ELightUnits::Candelas;
	LivingLight->Intensity = 58.0f;
	LivingLight->AttenuationRadius = 1200.0f;
	LivingLight->SetLightColor(FLinearColor(1.0f, 0.88f, 0.72f));
	LivingLight->SetCastShadows(false);
	LivingLight->RegisterComponent();

	// TV Ünitesi (Güney Duvarı - 136cm genişlik, 90cm yükseklik, orantılı modern TV)
	AddProp(LivingRoomRoot, TEXT("/Game/FireSimulation/Environment/FBX/televisionModern.televisionModern"),
		FVector(-200.0f, -860.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Koltuk Takımı (TV'ye bakan 2 rahat tekli berjer koltuk)
	AddProp(LivingRoomRoot, TEXT("/Game/FireSimulation/Environment/FBX/loungeChair.loungeChair"),
		FVector(-300.0f, -620.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	AddProp(LivingRoomRoot, TEXT("/Game/FireSimulation/Environment/FBX/loungeChair.loungeChair"),
		FVector(-100.0f, -620.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Orta Sehpa
	AddProp(LivingRoomRoot, TEXT("/Game/FireSimulation/Environment/FBX/table.table"),
		FVector(-200.0f, -730.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.18f, 0.18f, 0.18f), false);

	// Oturma Odası Halısı
	AddProp(LivingRoomRoot, TEXT("/Game/FireSimulation/Environment/FBX/carpet.carpet"),
		FVector(-200.0f, -680.0f, 1.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.28f, 0.28f, 0.10f), false);

	// Köşe Lambaderi (172cm boyunda lambader)
	AddProp(LivingRoomRoot, TEXT("/Game/FireSimulation/Environment/FBX/lampRoundFloor.lampRoundFloor"),
		FVector(-480.0f, -850.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Kitaplık / Vitrin Dolabı (Batı Duvarı - 187cm boyunda)
	AddProp(LivingRoomRoot, TEXT("/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors"),
		FVector(-560.0f, -380.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.22f, 0.22f, 0.22f), false);

	// Pencereler (Güney Duvarı, Dışarıyı Gören 2 Büyük Pencere)
	AddProp(LivingRoomRoot, TEXT("/Game/FireSimulation/Environment/FBX/window.window"),
		FVector(-400.0f, -895.0f, 160.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);
	AddProp(LivingRoomRoot, TEXT("/Game/FireSimulation/Environment/FBX/window.window"),
		FVector(20.0f, -895.0f, 160.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Tavan Duman Dedektörü ve Flaşör Kırmızı LED Işık
	UPointLightComponent* SmokeDetectorLED = NewObject<UPointLightComponent>(this);
	SmokeDetectorLED->SetupAttachment(LivingRoomRoot);
	SmokeDetectorLED->SetRelativeLocation(FVector(-200.0f, -500.0f, 390.0f));
	SmokeDetectorLED->IntensityUnits = ELightUnits::Candelas;
	SmokeDetectorLED->Intensity = 12.0f;
	SmokeDetectorLED->AttenuationRadius = 400.0f;
	SmokeDetectorLED->SetLightColor(FLinearColor(1.0f, 0.05f, 0.05f));
	SmokeDetectorLED->SetCastShadows(false);
	SmokeDetectorLED->RegisterComponent();
	EmergencyLights.Add(SmokeDetectorLED);
}

void AFireSceneBuilder::FurnishKitchen()
{
	// ================= 2. MUTFAK & YEMEK ALANI (X: -600 .. 350, Y: 100 .. 900) =================
	UPointLightComponent* KitchenLight = NewObject<UPointLightComponent>(this);
	KitchenLight->SetupAttachment(KitchenRoot);
	KitchenLight->SetRelativeLocation(FVector(-250.0f, 500.0f, 330.0f));
	KitchenLight->IntensityUnits = ELightUnits::Candelas;
	KitchenLight->Intensity = 55.0f;
	KitchenLight->AttenuationRadius = 1200.0f;
	KitchenLight->SetLightColor(FLinearColor(0.96f, 0.98f, 1.0f));
	KitchenLight->SetCastShadows(false);
	KitchenLight->RegisterComponent();

	// Mutfak Ocağı / Izgara (Kuzey Duvarı - Yangın odaklarından biri)
	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/grill.grill"),
		FVector(-450.0f, 850.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Mutfak Tezgahı ve Çekmece Dolapları
	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/desk.desk"),
		FVector(-300.0f, 850.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/drawer.drawer"),
		FVector(-150.0f, 850.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Buzdolabı / Mutfak Dolabı (Batı Duvarı)
	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors"),
		FVector(-560.0f, 600.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.22f, 0.22f, 0.22f), false);

	// Yemek Masası
	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/table.table"),
		FVector(-250.0f, 400.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Yemek Sandalyeleri (4 adet)
	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/chair.chair"),
		FVector(-250.0f, 310.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/chair.chair"),
		FVector(-250.0f, 490.0f, 0.0f), FRotator(0.0f, -90.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/chair.chair"),
		FVector(-340.0f, 400.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/chair.chair"),
		FVector(-160.0f, 400.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Mutfak Penceresi (Kuzey Duvarı - Tezgah Üstü Pencere)
	AddProp(KitchenRoot, TEXT("/Game/FireSimulation/Environment/FBX/window.window"),
		FVector(-250.0f, 895.0f, 160.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);
}

void AFireSceneBuilder::FurnishBedroom()
{
	// ================= 3. YATAK ODASI (X: 350 .. 1400, Y: -100 .. 900) =================
	UPointLightComponent* BedroomLight = NewObject<UPointLightComponent>(this);
	BedroomLight->SetupAttachment(BedroomRoot);
	BedroomLight->SetRelativeLocation(FVector(900.0f, 500.0f, 330.0f));
	BedroomLight->IntensityUnits = ELightUnits::Candelas;
	BedroomLight->Intensity = 52.0f;
	BedroomLight->AttenuationRadius = 1200.0f;
	BedroomLight->SetLightColor(FLinearColor(1.0f, 0.88f, 0.72f));
	BedroomLight->SetCastShadows(false);
	BedroomLight->RegisterComponent();

	// Tek Kişilik Yatak (212cm boy, 106cm en, ferah konum)
	BedMeshComp = AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/bedSingle.bedSingle"),
		FVector(900.0f, 760.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.19f, 0.19f, 0.19f), false);

	// Yastık (Kazazedenin Başının Altına Oturan Yastık Asseti)
	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/pillow.pillow"),
		FVector(900.0f, 760.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.19f, 0.19f, 0.19f), false);

	// Yatak Örtüsü / Nevresim (Yatağın Üzerine Serili Kumaş Örtü Asseti)
	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/cover.cover"),
		FVector(900.0f, 760.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.19f, 0.19f, 0.19f), false);

	// Yatak Başı Komodin
	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/cabinetBed.cabinetBed"),
		FVector(1080.0f, 760.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.24f, 0.24f, 0.24f), false);

	// Masa Lambası (Komodin üstü)
	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/lamp.lamp"),
		FVector(1080.0f, 760.0f, 55.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Yatak Odası Halısı (Yatak yanında)
	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/carpetWhite.carpetWhite"),
		FVector(900.0f, 550.0f, 1.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.25f, 0.25f, 0.10f), false);

	// Gardırop / Elbise Dolabı (Doğu Duvarı)
	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors"),
		FVector(1360.0f, 400.0f, 0.0f), FRotator(0.0f, -90.0f, 0.0f), FVector(0.22f, 0.22f, 0.22f), false);

	// Çalışma Masası ve Sandalyesi
	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/desk.desk"),
		FVector(600.0f, 850.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/chair.chair"),
		FVector(600.0f, 750.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Yatak Odası Pencereleri (Doğu Duvarı, Dışarıyı Gören 2 Büyük Pencere)
	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/window.window"),
		FVector(1395.0f, 650.0f, 160.0f), FRotator(0.0f, -90.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);
	AddProp(BedroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/window.window"),
		FVector(1395.0f, 200.0f, 160.0f), FRotator(0.0f, -90.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);
}

void AFireSceneBuilder::FurnishBathroom()
{
	// ================= 4. BANYO / ÇAMAŞIR ODASI (X: 350 .. 1400, Y: -900 .. -100) =================
	UPointLightComponent* BathLight = NewObject<UPointLightComponent>(this);
	BathLight->SetupAttachment(BathroomRoot);
	BathLight->SetRelativeLocation(FVector(850.0f, -500.0f, 330.0f));
	BathLight->IntensityUnits = ELightUnits::Candelas;
	BathLight->Intensity = 48.0f;
	BathLight->AttenuationRadius = 1100.0f;
	BathLight->SetLightColor(FLinearColor(0.92f, 0.96f, 1.0f));
	BathLight->SetCastShadows(false);
	BathLight->RegisterComponent();

	// Banyo Tezgahı / Lavabo Dolabı (Güney Duvarı)
	AddProp(BathroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/drawer.drawer"),
		FVector(850.0f, -850.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Havlu / Banyo Dolabı
	AddProp(BathroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/cabinetBed.cabinetBed"),
		FVector(650.0f, -850.0f, 0.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.24f, 0.24f, 0.24f), false);

	// Aynalı Banyo Boy Dolabı (Doğu Duvarı)
	AddProp(BathroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors"),
		FVector(1360.0f, -600.0f, 0.0f), FRotator(0.0f, -90.0f, 0.0f), FVector(0.22f, 0.22f, 0.22f), false);

	// Banyo Paspası
	AddProp(BathroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/carpetWhite.carpetWhite"),
		FVector(850.0f, -650.0f, 1.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.20f, 0.20f, 0.10f), false);

	// Dinlenme Sandalyesi
	AddProp(BathroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/chair.chair"),
		FVector(1100.0f, -800.0f, 0.0f), FRotator(0.0f, 45.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);

	// Banyo Penceresi (Güney Duvarı)
	AddProp(BathroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/window.window"),
		FVector(850.0f, -895.0f, 190.0f), FRotator(0.0f, 0.0f, 0.0f), FVector(0.18f, 0.18f, 0.18f), false);

	// Banyo Giriş Kapısı (Aralık duran kapı kanadı)
	AddProp(BathroomRoot, TEXT("/Game/FireSimulation/Environment/FBX/door.door"),
		FVector(650.0f, -100.0f, 0.0f), FRotator(0.0f, -40.0f, 0.0f), FVector(0.20f, 0.20f, 0.20f), false);
}

void AFireSceneBuilder::SpawnHazardsAndVictims()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// ==================== EV İÇİ YANGIN ODAKLARI (TOPLAM 5 FARKLI ODAK) ====================
	// 1. Yangın 1: Oturma odasında yanan sehpa / koltuk (Katı A Sınıfı Yangın)
	AFireActor* Fire1 = World->SpawnActor<AFireActor>(AFireActor::StaticClass(),
		GetActorLocation() + FVector(-200.0f, -730.0f, 25.0f), FRotator::ZeroRotator, SpawnParams);
	if (Fire1)
	{
		Fire1->FireClass = EFireClass::ClassA_Solid;
		Fire1->CurrentIntensity = 100.0f;
	}

	// 2. Yangın 2: Mutfakta ocak/ızgara alevi (Elektrik/Mutfak C Sınıfı Yangın)
	AFireActor* Fire2 = World->SpawnActor<AFireActor>(AFireActor::StaticClass(),
		GetActorLocation() + FVector(-450.0f, 850.0f, 35.0f), FRotator::ZeroRotator, SpawnParams);
	if (Fire2)
	{
		Fire2->FireClass = EFireClass::ClassC_Electrical;
		Fire2->CurrentIntensity = 100.0f;
	}

	// 3. Yangın 3: Yatak odasında çalışma masası / elektrik prizi arızası (C Sınıfı Yangın)
	AFireActor* Fire3 = World->SpawnActor<AFireActor>(AFireActor::StaticClass(),
		GetActorLocation() + FVector(600.0f, 850.0f, 30.0f), FRotator::ZeroRotator, SpawnParams);
	if (Fire3)
	{
		Fire3->FireClass = EFireClass::ClassC_Electrical;
		Fire3->CurrentIntensity = 100.0f;
	}

	// 4. Yangın 4: Giriş koridoru geçişinde yanan alan (A Sınıfı Yangın)
	AFireActor* Fire4 = World->SpawnActor<AFireActor>(AFireActor::StaticClass(),
		GetActorLocation() + FVector(100.0f, 0.0f, 20.0f), FRotator::ZeroRotator, SpawnParams);
	if (Fire4)
	{
		Fire4->FireClass = EFireClass::ClassA_Solid;
		Fire4->CurrentIntensity = 100.0f;
	}

	// 5. Yangın 5: Banyoda elektrikli ısıtıcı / havluluk arızası (C Sınıfı Yangın)
	AFireActor* Fire5 = World->SpawnActor<AFireActor>(AFireActor::StaticClass(),
		GetActorLocation() + FVector(650.0f, -750.0f, 25.0f), FRotator::ZeroRotator, SpawnParams);
	if (Fire5)
	{
		Fire5->FireClass = EFireClass::ClassC_Electrical;
		Fire5->CurrentIntensity = 100.0f;
	}

	// 6. Duman Hacmi: Tüm evi kaplayan zehirli duman ve gerçekçi yangın atmosferi
	ASmokeHazardVolume* SmokeVol = World->SpawnActor<ASmokeHazardVolume>(ASmokeHazardVolume::StaticClass(),
		GetActorLocation() + FVector(400.0f, 0.0f, 200.0f), FRotator::ZeroRotator, SpawnParams);

	// ==================== KAZAZEDELER (KIYAFETLİ VE EVİN İÇİNDE) ====================
	// 7. KAZAZEDE 1 (YATAK ODASI): Tam yatağın ve yastığın üzerinde yatan yaralı kazazede (Mavi Pijama Takımlı)
	FVector Victim1Location = GetActorLocation() + FVector(900.0f, 760.0f, 102.0f);
	FRotator Victim1Rotation = FRotator(0.0f, 180.0f, 0.0f);

	if (BedMeshComp && BedMeshComp->GetStaticMesh())
	{
		// Yatağın dünyadaki kesin 3D sınırlarını ve merkezini al
		const FBoxSphereBounds BedBounds = BedMeshComp->CalcBounds(BedMeshComp->GetComponentTransform());
		// Yatak merkezinin dünya koordinatı (kenara veya yere düşmeyi kesin engeller)
		Victim1Location.X = BedBounds.Origin.X;
		Victim1Location.Y = BedBounds.Origin.Y;

		// Şilte üst yüzeyi tabandan ~42cm yukarıdadır.
		// CivilianVictim iskeletinin bağıl konumu Z=-60.0f olduğundan:
		// Victim1Location.Z = ŞilteYüzeyiZ + 60.0f yapıldığında kazazede tam yatağın üzerine uzanır!
		const float BedBottomZ = BedBounds.Origin.Z - BedBounds.BoxExtent.Z;
		Victim1Location.Z = BedBottomZ + 42.0f + 60.0f;

		// Kazazedenin yatış doğrultusu yatak ile aynı (Başı yastık tarafında, ayakları ayakucunda)
		Victim1Rotation = BedMeshComp->GetComponentRotation();
	}

	ACivilianVictim* Victim1 = World->SpawnActor<ACivilianVictim>(ACivilianVictim::StaticClass(),
		Victim1Location, Victim1Rotation, SpawnParams);
	if (Victim1)
	{
		Victim1->OutfitStyle = 0; // Gece Pijaması (Mavi Pijama Takımı)
		Victim1->ApplyCivilianClothing();
	}

	// 8. KAZAZEDE 2 (OTURMA ODASI): Dumandan kaçarken salon halısı üzerinde baygın düşmüş kazazede (Bordo Kazak & Kot Pantolon)
	// Z = 65.0f (Skeletal mesh Z=-60 bağıl konumuyla zemin Z=0 üzerindeki halıya tam basar, zemine gömülmez)
	ACivilianVictim* Victim2 = World->SpawnActor<ACivilianVictim>(ACivilianVictim::StaticClass(),
		GetActorLocation() + FVector(-200.0f, -500.0f, 65.0f), FRotator(0.0f, -90.0f, 0.0f), SpawnParams);
	if (Victim2)
	{
		Victim2->OutfitStyle = 1; // Günlük Kıyafet (Bordo Triko Kazak & Kot Pantolon)
		Victim2->ApplyCivilianClothing();
	}
}

void AFireSceneBuilder::BuildOutsideEmergencyArea()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 1. Dış Saha Zemin Plakası (Sokak / Kaldırım Alanı, Z = 0.0f seviyesinde, 14m x 20m genişlik)
	UMaterialInterface* StreetMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FireSimulation/Environment/FBX/metalDark.metalDark"));
	AddWallOrFloor(OutsideStreetRoot, FVector(-1300.0f, 0.0f, -10.0f), FVector(14.0f, 20.0f, 0.2f), StreetMat);

	// 2. Güvenli Ambulans Tahliye Noktası (Kullanıcının sahneye ekleyeceği ambulansın yanında park edeceği alan)
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<AEvacuationZone>(AEvacuationZone::StaticClass(),
		GetActorLocation() + FVector(-950.0f, 500.0f, 5.0f), FRotator::ZeroRotator, SpawnParams);

	// 3. İtfaiye Aracı (Güney tarafında kaldırımda park halinde, küçültülmüş ve orantılı)
	SpawnEmergencyVehicle(OutsideStreetRoot, FVector(-1400.0f, -500.0f, 10.0f), FRotator(0.0f, 0.0f, 0.0f), false);

	// 4. Yangın Hidrantı (İtfaiye aracının yanında, su ve tüp ikmal noktası)
	AddProp(OutsideStreetRoot, TEXT("/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body"),
		FVector(-950.0f, -500.0f, 0.0f), FRotator::ZeroRotator, FVector(1.0f, 1.0f, 1.0f), true);
}
