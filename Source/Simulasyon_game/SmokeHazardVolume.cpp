// Copyright Epic Games, Inc. All Rights Reserved.

#include "SmokeHazardVolume.h"
#include "FirefighterCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

ASmokeHazardVolume::ASmokeHazardVolume()
{
	PrimaryActorTick.bCanEverTick = true;

	SmokeBox = CreateDefaultSubobject<UBoxComponent>(TEXT("SmokeBox"));
	RootComponent = SmokeBox;
	SmokeBox->SetBoxExtent(FVector(1000.0f, 900.0f, 175.0f));
	SmokeBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	SmokeBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SmokeBox->SetCollisionResponseToAllChannels(ECR_Overlap);
	SmokeBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	SmokePostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("SmokePostProcess"));
	SmokePostProcess->SetupAttachment(RootComponent);
	SmokePostProcess->bUnbound = false; // Yalnızca duman hacmi içine girildiğinde aktif olur!
	SmokePostProcess->Priority = 50.0f;

	// Gerçekçi yangın dumanı atmosfer ayarları (Asla zifiri karanlık yapmaz, fener ve oda ışıklarını net gösterir):
	FPostProcessSettings& S = SmokePostProcess->Settings;

	// 1. Doğal pozlama (Lumen ve fener ışığı odayı rahat ve net aydınlatsın)
	S.bOverride_AutoExposureMethod = false;
	S.bOverride_AutoExposureBias = true;
	S.AutoExposureBias = -0.3f; // Hafif loş ama net ve ferah

	// 2. Hafif kenar kararması (Vignette) ve duman tanecikleri (Film Grain)
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.35f;
	S.bOverride_FilmGrainIntensity = true;
	S.FilmGrainIntensity = 0.25f;

	// 3. Zehirli duman renk tonlaması
	S.bOverride_ColorSaturation = true;
	S.ColorSaturation = FVector4(0.88f, 0.85f, 0.82f, 1.0f);

	// 4. Sıcaklık ve duman katsayısı kırınımı (Hafif kromatik aberasyon)
	S.bOverride_SceneFringeIntensity = true;
	S.SceneFringeIntensity = 0.6f;
}

void ASmokeHazardVolume::BeginPlay()
{
	Super::BeginPlay();

	SmokeBox->OnComponentBeginOverlap.AddDynamic(this, &ASmokeHazardVolume::OnOverlapBegin);
	SmokeBox->OnComponentEndOverlap.AddDynamic(this, &ASmokeHazardVolume::OnOverlapEnd);
}

void ASmokeHazardVolume::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ASmokeHazardVolume::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (AFirefighterCharacter* Firefighter = Cast<AFirefighterCharacter>(OtherActor))
	{
		Firefighter->SetInSmokeZone(true);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(7, 4.0f, FColor::Orange,
				TEXT("⚠️ YOĞUN DUMAN BÖLGESİNE GİRİLDİ! Oksijen tüpü devrede. El Fenerini Açık Tutun [F]!"));
		}
	}
}

void ASmokeHazardVolume::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (AFirefighterCharacter* Firefighter = Cast<AFirefighterCharacter>(OtherActor))
	{
		Firefighter->SetInSmokeZone(false);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(7, 3.0f, FColor::Cyan, TEXT("✅ Duman bölgesinden çıkıldı. Temiz hava."));
		}
	}
}

