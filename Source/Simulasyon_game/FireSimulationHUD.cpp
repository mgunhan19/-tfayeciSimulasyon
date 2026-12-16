// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireSimulationHUD.h"
#include "FireClassificationDataAsset.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Engine/Texture2D.h"
#include "FireMissionManager.h"
#include "FirefighterCharacter.h"
#include "FireExtinguisher.h"
#include "FireActor.h"
#include "CivilianVictim.h"
#include "FireAudioHelper.h"
#include "FireTruckVehicle.h"
#include "FireStationPole.h"
#include "EmergencyMedKitActor.h"
#include "FireScenarioManager.h"
#include "FireSimGameInstance.h"
#include "Scenarios/ScenarioDataAsset.h"
#include "Scenarios/ScenarioIntroDirector.h"
#include "Scenarios/WildfireWindController.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

AFireSimulationHUD::AFireSimulationHUD()
{
	bShowHUD = true;
	bIsMissionPanelExpanded = false; // Başlangıçta kompakt mod (az yer kaplar)
}

void AFireSimulationHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GetWorld())
	{
		return;
	}

	AFireMissionManager* Manager = nullptr;
	for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
	{
		Manager = *It;
		break;
	}

	if (!Manager)
	{
		return;
	}

	APlayerController* PC = GetOwningPlayerController();
	AFireTruckVehicle* DrivenTruck = PC ? Cast<AFireTruckVehicle>(PC->GetPawn()) : nullptr;

	if (Manager->MissionStatus == EMissionStatus::SelectingScenario)
	{
		DrawScenarioSelectionMenu(Manager);
		return;
	}

	if (Manager->MissionStatus == EMissionStatus::IntroCinematic)
	{
		DrawIntroCinematicOverlay(Manager);
		return;
	}

	if (Manager->MissionStatus == EMissionStatus::Victory)
	{
		DrawCenteredVictoryScreen(Manager);
	}
	else if (Manager->MissionStatus == EMissionStatus::Failed)
	{
		DrawCenteredDefeatScreen(Manager);
	}
	else
	{
		DrawInGameOverlay(Manager);
		DrawPriorityAndGuidanceOverlay(Manager);

		// AŞAMA 2: Merkez İhbar Kartı (Sinematik sonrası 9 sn) & Olay Yeri Varış Bildirimi (5.5 sn)
		if (Manager->DispatchCardTimer > 0.0f && GEngine)
		{
			UFont* MF = GEngine->GetMediumFont();
			UFont* SF = GEngine->GetSmallFont();
			const float CW = 740.0f, CH = 98.0f;
			const float CX = (Canvas->SizeX - CW) * 0.5f, CY = 26.0f;
			DrawRect(FLinearColor(0.03f, 0.05f, 0.09f, 0.94f), CX, CY, CW, CH);
			DrawRect(FLinearColor(1.0f, 0.35f, 0.08f, 0.98f), CX, CY, CW, 4.0f);
			const FString ClassTag = UFireClassificationDataAsset::GetFireClassShortName(Manager->ActiveFireClass);
			FCanvasTextItem D1(FVector2D(CX + 18.0f, CY + 10.0f), FText::FromString(FString::Printf(TEXT("📻 MERKEZ İHBARI  |  %s  [%s]"), *Manager->GetScenarioDisplayName().ToUpper(), *ClassTag)), MF, FLinearColor(1.0f, 0.78f, 0.22f));
			Canvas->DrawItem(D1);
			const FString D2Str = !Manager->ActiveDispatchMessage.IsEmpty() ? Manager->ActiveDispatchMessage : TEXT("İtfaiye aracına binin ([E]) ve yeşil yönlendirme oklarını takip ederek olay yerine intikal edin!");
			FCanvasTextItem D2(FVector2D(CX + 18.0f, CY + 40.0f), FText::FromString(D2Str), SF, FLinearColor(0.90f, 0.95f, 1.0f));
			Canvas->DrawItem(D2);
			if (!Manager->ActiveIncidentClassDescription.IsEmpty())
			{
				FCanvasTextItem D3(FVector2D(CX + 18.0f, CY + 66.0f), FText::FromString(FString::Printf(TEXT("🔥 İHBAR SINIFI: %s"), *Manager->ActiveIncidentClassDescription)), SF, FLinearColor(1.0f, 0.65f, 0.25f));
				Canvas->DrawItem(D3);
			}
		}
		else if (Manager->ArrivalBannerTimer > 0.0f && GEngine)
		{
			UFont* MF = GEngine->GetMediumFont();
			const float CW = 560.0f, CH = 52.0f;
			const float CX = (Canvas->SizeX - CW) * 0.5f, CY = 28.0f;
			DrawRect(FLinearColor(0.03f, 0.14f, 0.08f, 0.95f), CX, CY, CW, CH);
			DrawRect(FLinearColor(0.20f, 1.0f, 0.48f, 0.98f), CX, CY, CW, 3.0f);
			FCanvasTextItem A1(FVector2D(CX + 22.0f, CY + 14.0f), FText::FromString(TEXT("✅ OLAY YERİNE ULAŞILDI — OPERASYON BAŞLADI!")), MF, FLinearColor(0.35f, 1.0f, 0.60f));
			Canvas->DrawItem(A1);
		}

		// AŞAMA 1: Yanlış Söndürme Maddesi / Tehlikeli Reaksiyon Uyarı Bandı
		if (Manager->HUDWarningTimer > 0.0f && !Manager->HUDWarningMessage.IsEmpty() && GEngine)
		{
			UFont* MF = GEngine->GetMediumFont();
			const float WW = 780.0f, WH = 54.0f;
			const float WX = (Canvas->SizeX - WW) * 0.5f;
			const float WY = (Manager->DispatchCardTimer > 0.0f) ? 134.0f : 92.0f;
			const float Pulse = 0.72f + 0.28f * FMath::Sin(GetWorld()->GetTimeSeconds() * 10.0f);
			DrawRect(FLinearColor(0.22f * Pulse, 0.02f, 0.02f, 0.95f), WX, WY, WW, WH);
			DrawRect(Manager->HUDWarningColor, WX, WY, WW, 4.0f);
			DrawRect(Manager->HUDWarningColor, WX, WY + WH - 3.0f, WW, 3.0f);
			FCanvasTextItem WItem(FVector2D(WX + 18.0f, WY + 16.0f), FText::FromString(FString::Printf(TEXT("⚠️ %s"), *Manager->HUDWarningMessage)), MF, FLinearColor(1.0f, 0.92f, 0.75f));
			Canvas->DrawItem(WItem);
		}

		if (DrivenTruck)
		{
			DrawDrivingOverlay(DrivenTruck);
		}
		else
		{
			if (AFirefighterCharacter* Firefighter = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
			{
				if (Firefighter->bIsThermalVisionActive)
				{
					DrawThermalOverlay(Firefighter);
				}
				if (!Firefighter->bIsSleepingInBed)
				{
					DrawFirefighterVitals(Firefighter);
				}
			}
			DrawCrosshair();
		}
	}
}

void AFireSimulationHUD::DrawDrivingOverlay(AFireTruckVehicle* Truck)
{
	if (!Canvas || !Truck) return;

	UFont* LargeFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : LargeFont;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : MedFont;
	if (!MedFont) return;

	const float DashW = 720.0f;
	const float DashH = 128.0f;
	const float DashX = (Canvas->SizeX - DashW) * 0.5f;
	const float DashY = Canvas->SizeY - DashH - 22.0f;

	// Koyu cam gösterge paneli
	DrawRect(FLinearColor(0.012f, 0.025f, 0.045f, 0.94f), DashX, DashY, DashW, DashH);
	DrawRect(FLinearColor(0.95f, 0.2f, 0.2f, 0.95f), DashX, DashY, DashW, 3.0f);

	// Hız göstergesi & Dinamik Renk
	const float SpeedKmH = Truck->GetSpeedKmH();
	const FLinearColor SpeedColor = (SpeedKmH > 1.0f) ? FLinearColor(0.2f, 0.95f, 0.4f) : FLinearColor(1.0f, 0.85f, 0.2f);
	const FString SpeedText = FString::Printf(TEXT("🚒 HIZ: %.0f KM/S"), SpeedKmH);
	FCanvasTextItem SpeedItem(FVector2D(DashX + 22.0f, DashY + 10.0f), FText::FromString(SpeedText), LargeFont ? LargeFont : MedFont, SpeedColor);
	Canvas->DrawItem(SpeedItem);

	// Hız Çubuğu (Speedometer Bar)
	const float BarW = 160.0f;
	const float BarH = 6.0f;
	const float BarX = DashX + 24.0f;
	const float BarY = DashY + 36.0f;
	DrawRect(FLinearColor(0.12f, 0.16f, 0.22f, 0.8f), BarX, BarY, BarW, BarH);
	const float SpeedRatio = FMath::Clamp(SpeedKmH / 60.0f, 0.0f, 1.0f);
	if (SpeedRatio > 0.01f)
	{
		DrawRect(SpeedColor, BarX, BarY, BarW * SpeedRatio, BarH);
	}

	// Kamera durumu (C Tuşu)
	const FString CamText = Truck->bIsHoodCamActive ? TEXT("🎥 KAMERA: KOKPİT [C]") : TEXT("🎥 KAMERA: DIŞ TAKİP [C]");
	FCanvasTextItem CamItem(FVector2D(DashX + 240.0f, DashY + 14.0f), FText::FromString(CamText), MedFont, FLinearColor(0.25f, 0.85f, 1.0f));
	Canvas->DrawItem(CamItem);

	// Siren durumu (H Tuşu)
	const FString SirenText = Truck->bSirensActive ? TEXT("🚨 SİREN: AÇIK [H]") : TEXT("🚨 SİREN: KAPALI [H]");
	FCanvasTextItem SirenItem(FVector2D(DashX + DashW - 200.0f, DashY + 14.0f), FText::FromString(SirenText), MedFont, Truck->bSirensActive ? FLinearColor(0.2f, 0.95f, 0.4f) : FLinearColor(0.6f, 0.6f, 0.6f));
	Canvas->DrawItem(SirenItem);

	// Navigasyon rehberi + Canlı GPS Mesafe Göstergesi
	float DistMeters = 0.0f;
	bool bArrived = false;
	for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
	{
		DistMeters = It->GetDistanceToIncidentMeters();
		bArrived = It->bArrivedAtScene;
		break;
	}
	const FString NavText = bArrived
		? TEXT("✅ OLAY YERİNE ULAŞILDI! [E] Araçtan İn  |  [R] Hortum Çek  |  [K] Merdiven İndir")
		: FString::Printf(TEXT("🧭 OLAY YERİNE MESAFE: %.0f m  —  Yeşil yönlendirme oklarını takip edin!"), DistMeters);
	FCanvasTextItem NavItem(FVector2D(DashX + 22.0f, DashY + 52.0f), FText::FromString(NavText), SmallFont, bArrived ? FLinearColor(0.25f, 1.0f, 0.55f) : FLinearColor(0.35f, 0.9f, 1.0f));
	Canvas->DrawItem(NavItem);

	// Kontroller
	const FString CtrlText = TEXT("👉 W/↑: İleri (Gaz)  |  S/↓: Geri/Fren  |  A: Sola Dön  |  D: Sağa Dön  |  C: Kamera  |  E: İn");
	FCanvasTextItem CtrlItem(FVector2D(DashX + 22.0f, DashY + 76.0f), FText::FromString(CtrlText), SmallFont, FLinearColor(0.85f, 0.92f, 0.98f));
	Canvas->DrawItem(CtrlItem);

	// Araç Su ve AFFF Köpük Tankı Seviye Göstergeleri
	const float TankY = DashY + 100.0f;
	const float TankBarW = 170.0f;
	const float TankBarH = 10.0f;
	// Su tankı
	FCanvasTextItem WtLbl(FVector2D(DashX + 22.0f, TankY - 2.0f), FText::FromString(FString::Printf(TEXT("SU TANKI: %.0fL"), Truck->CurrentWaterTankLiters)), SmallFont, FLinearColor(0.35f, 0.85f, 1.0f));
	Canvas->DrawItem(WtLbl);
	DrawRect(FLinearColor(0.10f, 0.14f, 0.20f, 0.9f), DashX + 152.0f, TankY + 2.0f, TankBarW, TankBarH);
	DrawRect(FLinearColor(0.20f, 0.72f, 1.0f, 0.98f), DashX + 152.0f, TankY + 2.0f, TankBarW * Truck->GetWaterTankRatio(), TankBarH);

	// Köpük tankı
	FCanvasTextItem FmLbl(FVector2D(DashX + 355.0f, TankY - 2.0f), FText::FromString(FString::Printf(TEXT("KÖPÜK TANKI: %.0fL"), Truck->CurrentFoamTankLiters)), SmallFont, FLinearColor(1.0f, 0.96f, 0.72f));
	Canvas->DrawItem(FmLbl);
	DrawRect(FLinearColor(0.10f, 0.14f, 0.20f, 0.9f), DashX + 510.0f, TankY + 2.0f, TankBarW, TankBarH);
	DrawRect(FLinearColor(0.98f, 0.94f, 0.65f, 0.98f), DashX + 510.0f, TankY + 2.0f, TankBarW * Truck->GetFoamTankRatio(), TankBarH);
}

void AFireSimulationHUD::EnsureUITexturesLoaded()
{
	if (bUITexturesInitialized) return;
	bUITexturesInitialized = true;

	auto LoadUI = [](const TCHAR* FileName) -> UTexture2D*
	{
		const FString FullPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("FireSimulation/UI"), FileName);
		if (FPaths::FileExists(FullPath))
		{
			return FImageUtils::ImportFileAsTexture2D(FullPath);
		}
		return nullptr;
	};

	TexKioskFrame = LoadUI(TEXT("UI_Kiosk_Frame.png"));
	TexAlertBanner = LoadUI(TEXT("UI_Banner_Alert.png"));
	TexBtnNavy = LoadUI(TEXT("UI_Btn_Navy.png"));
	TexBtnFire = LoadUI(TEXT("UI_Btn_Fire.png"));
	TexBtnGreen = LoadUI(TEXT("UI_Btn_Green.png"));
	TexBtnRed = LoadUI(TEXT("UI_Btn_Red.png"));
	TexSurvivalCard = LoadUI(TEXT("UI_Card_Survival.png"));
	TexMedicalCard = LoadUI(TEXT("UI_Card_Medical.png"));
}

void AFireSimulationHUD::DrawUITexture(UTexture2D* Tex, float X, float Y, float W, float H, const FLinearColor& Tint)
{
	if (!Canvas || !Tex || !Tex->GetResource()) return;
	FCanvasTileItem Tile(FVector2D(X, Y), Tex->GetResource(), FVector2D(W, H), Tint);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void AFireSimulationHUD::DrawTacticalPanel(float X, float Y, float W, float H, const FLinearColor& HeaderColor, const FLinearColor& AccentColor, const FString& HeaderTitle, float HeaderH)
{
	if (!Canvas) return;

	// 1. Dış metalik çelik çerçeve (beveled industrial frame — Referans Görsel 4 tarzı)
	const FLinearColor OuterMetal(0.32f, 0.37f, 0.44f, 0.96f);
	const FLinearColor DarkBevel(0.06f, 0.08f, 0.11f, 0.98f);
	const FLinearColor PanelBody(0.035f, 0.048f, 0.068f, 0.95f);

	DrawRect(OuterMetal, X - 2.0f, Y - 2.0f, W + 4.0f, H + 4.0f);
	DrawRect(DarkBevel, X, Y, W, H);
	DrawRect(PanelBody, X + 2.0f, Y + 2.0f, W - 4.0f, H - 4.0f);

	// 2. Üst renkli komuta başlık plakası (Crimson / SteelBlue / Emerald / Amber)
	if (!HeaderTitle.IsEmpty() && HeaderH > 0.0f)
	{
		DrawRect(HeaderColor, X + 2.0f, Y + 2.0f, W - 4.0f, HeaderH);
		DrawRect(AccentColor, X + 2.0f, Y + 2.0f, W - 4.0f, 2.5f);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), X + 2.0f, Y + 2.0f + HeaderH, W - 4.0f, 1.5f);

		// Sol kalkan rozet şeridi
		DrawRect(AccentColor, X + 2.0f, Y + 2.0f, 6.0f, HeaderH);

		if (UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr)
		{
			FCanvasTextItem TitleItem(FVector2D(X + 15.0f, Y + 6.0f), FText::FromString(HeaderTitle), SmallFont, FLinearColor::White);
			Canvas->DrawItem(TitleItem);
		}
	}
	else
	{
		DrawRect(AccentColor, X + 2.0f, Y + 2.0f, W - 4.0f, 2.5f);
	}

	// 3. Köşe metalik perçin noktaları (taktiksel kiosk görünümü)
	const FLinearColor Rivet(0.62f, 0.68f, 0.76f, 0.85f);
	DrawRect(Rivet, X + 4.0f, Y + H - 7.0f, 3.0f, 3.0f);
	DrawRect(Rivet, X + W - 7.0f, Y + H - 7.0f, 3.0f, 3.0f);
}

void AFireSimulationHUD::DrawFirefighterVitals(AFirefighterCharacter* Firefighter)
{
	if (!Canvas || !Firefighter) return;

	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : SmallFont;
	if (!SmallFont) return;

	const float BoxW = 395.0f;
	const float BoxH = 228.0f;
	const float BoxX = 42.0f;
	const float BoxY = Canvas->SizeY - BoxH - 26.0f;

	// Taktiksel Metalik Komuta Paneli (Referans Görsel 4 stili)
	DrawTacticalPanel(BoxX, BoxY, BoxW, BoxH,
		FLinearColor(0.46f, 0.08f, 0.07f, 0.96f),
		FLinearColor(0.95f, 0.24f, 0.16f, 1.0f),
		TEXT("112 PERSONEL TELEMETRI  |  EKIP-57"), 26.0f);

	auto DrawVitalBar = [&](float RowY, const FString& Label, float Ratio, const FString& ValStr, const FLinearColor& FillColor)
	{
		FCanvasTextItem Lbl(FVector2D(BoxX + 14.0f, RowY), FText::FromString(Label), SmallFont, FLinearColor(0.84f, 0.90f, 0.96f));
		Canvas->DrawItem(Lbl);

		const float BarX = BoxX + 114.0f;
		const float BarW = 166.0f;
		const float BarH = 10.0f;
		DrawRect(FLinearColor(0.18f, 0.22f, 0.28f, 0.95f), BarX - 1.0f, RowY + 3.0f, BarW + 2.0f, BarH + 2.0f);
		DrawRect(FLinearColor(0.06f, 0.08f, 0.12f, 0.95f), BarX, RowY + 4.0f, BarW, BarH);
		DrawRect(FillColor, BarX, RowY + 4.0f, BarW * FMath::Clamp(Ratio, 0.0f, 1.0f), BarH);

		FCanvasTextItem Val(FVector2D(BarX + BarW + 10.0f, RowY), FText::FromString(ValStr), SmallFont, FillColor);
		Canvas->DrawItem(Val);
	};

	const float HealthRatio = Firefighter->GetHealthRatio();
	const FLinearColor HealthCol = (HealthRatio < 0.35f) ? FLinearColor(1.0f, 0.25f, 0.25f) : FLinearColor(0.22f, 0.90f, 0.48f);
	DrawVitalBar(BoxY + 38.0f, TEXT("SAGLIK"), HealthRatio, FString::Printf(TEXT("%%%.0f"), HealthRatio * 100.0f), HealthCol);

	const float OxyRatio = Firefighter->GetOxygenRatio();
	const FLinearColor OxyCol = (OxyRatio < 0.30f) ? FLinearColor(1.0f, 0.3f, 0.2f) : FLinearColor(0.26f, 0.82f, 1.0f);
	DrawVitalBar(BoxY + 60.0f, TEXT("OKSIJEN"), OxyRatio, FString::Printf(TEXT("%%%.0f"), OxyRatio * 100.0f), OxyCol);

	const float WaterRatio = Firefighter->EquippedExtinguisher ? Firefighter->EquippedExtinguisher->GetCapacityRatio() : 0.0f;
	const FString WaterVal = (Firefighter->bHasTruckHose && Firefighter->EquippedExtinguisher)
		? FString::Printf(TEXT("%.0fL %s"), Firefighter->EquippedExtinguisher->CurrentCapacity, Firefighter->bHoseValveOpen ? TEXT("ACIK") : TEXT("KAPALI"))
		: TEXT("ARACTAN [R]");
	DrawVitalBar(BoxY + 82.0f, TEXT("SU TANKI"), Firefighter->bHasTruckHose ? WaterRatio : 0.0f, WaterVal, FLinearColor(0.18f, 0.65f, 1.0f));

	const float FoamRatio = Firefighter->EquippedExtinguisher ? Firefighter->EquippedExtinguisher->GetFoamCapacityRatio() : 0.0f;
	const FString FoamVal = (Firefighter->bHasTruckHose && Firefighter->EquippedExtinguisher)
		? FString::Printf(TEXT("%.0fL (AFFF)"), Firefighter->EquippedExtinguisher->CurrentFoamCapacity)
		: TEXT("HAZIR");
	DrawVitalBar(BoxY + 104.0f, TEXT("KOPUK TANK"), Firefighter->bHasTruckHose ? FoamRatio : 1.0f, FoamVal, FLinearColor(0.98f, 0.94f, 0.65f));

	const float TempRatio = FMath::Clamp((Firefighter->BodyTemperature - 37.0f) / 45.0f, 0.0f, 1.0f);
	const FLinearColor TempCol = (Firefighter->BodyTemperature > Firefighter->MaxSafeTemperature)
		? FLinearColor(1.0f, 0.2f, 0.15f)
		: ((Firefighter->BodyTemperature > 48.0f) ? FLinearColor(1.0f, 0.72f, 0.15f) : FLinearColor(0.45f, 0.92f, 0.65f));
	DrawVitalBar(BoxY + 126.0f, TEXT("VUCUT ISI"), TempRatio, FString::Printf(TEXT("%.0f C"), Firefighter->BodyTemperature), TempCol);

	// Hortum Nozul Madde Seçimi Şeridi ([Q] / [B]: SU | KÖPÜK | KURU TOZ)
	const float AgY = BoxY + 150.0f;
	DrawRect(FLinearColor(0.06f, 0.09f, 0.14f, 0.96f), BoxX + 6.0f, AgY, BoxW - 12.0f, 24.0f);
	const EExtinguisherAgentType CurAgent = Firefighter->EquippedExtinguisher ? Firefighter->EquippedExtinguisher->AgentType : EExtinguisherAgentType::Water;
	auto DrawAgentPill = [&](float PX, float PW, const FString& Name, bool bSelected, const FLinearColor& ActiveCol)
	{
		DrawRect(bSelected ? ActiveCol : FLinearColor(0.12f, 0.15f, 0.20f, 0.85f), PX, AgY + 3.0f, PW, 18.0f);
		FCanvasTextItem PillTxt(FVector2D(PX + 8.0f, AgY + 4.0f), FText::FromString(Name), SmallFont, bSelected ? FLinearColor(0.02f, 0.04f, 0.08f) : FLinearColor(0.65f, 0.72f, 0.80f));
		Canvas->DrawItem(PillTxt);
	};
	FCanvasTextItem AgLbl(FVector2D(BoxX + 12.0f, AgY + 4.0f), FText::FromString(TEXT("[Q] NOZUL:")), SmallFont, FLinearColor(0.85f, 0.90f, 0.96f));
	Canvas->DrawItem(AgLbl);
	DrawAgentPill(BoxX + 104.0f, 76.0f, TEXT("SU"), Firefighter->bHasTruckHose && CurAgent == EExtinguisherAgentType::Water, FLinearColor(0.28f, 0.82f, 1.0f));
	DrawAgentPill(BoxX + 186.0f, 102.0f, TEXT("KOPUK"), Firefighter->bHasTruckHose && CurAgent == EExtinguisherAgentType::Foam, FLinearColor(1.0f, 0.95f, 0.65f));
	DrawAgentPill(BoxX + 294.0f, 110.0f, TEXT("KURU TOZ"), Firefighter->bHasTruckHose && CurAgent == EExtinguisherAgentType::DryChemicalPowder, FLinearColor(1.0f, 0.74f, 0.28f));

	// Alt durum ve tuş şeridi
	DrawRect(FLinearColor(0.08f, 0.11f, 0.16f, 0.95f), BoxX + 6.0f, BoxY + 178.0f, BoxW - 12.0f, 42.0f);
	const FString ActiveToolStr = (Firefighter->ActiveTool == EFirefighterTool::FireAxe) ? TEXT("BALTA") : (Firefighter->bHasTruckHose ? TEXT("HORTUM") : TEXT("SERBEST"));
	const FString StanceStr = Firefighter->bIsCrouchingLow ? TEXT("EGIK") : TEXT("AYAKTA");
	const FString ThermalStr = Firefighter->bIsThermalVisionActive ? TEXT("TERMAL: ACIK") : TEXT("TERMAL: KAPALI");
	const FString GearLine = FString::Printf(TEXT("%s  |  %s  |  %s"), *ActiveToolStr, *StanceStr, *ThermalStr);
	FCanvasTextItem GearItem(FVector2D(BoxX + 14.0f, BoxY + 182.0f), FText::FromString(GearLine), SmallFont, FLinearColor(0.98f, 0.86f, 0.25f));
	Canvas->DrawItem(GearItem);

	const FString HintLine = TEXT("[R] Hortum  [Q/B] Madde  [2] Balta  [3/N] Termal  [G] Telsiz");
	FCanvasTextItem HintItem(FVector2D(BoxX + 14.0f, BoxY + 200.0f), FText::FromString(HintLine), SmallFont, FLinearColor(0.68f, 0.78f, 0.88f));
	Canvas->DrawItem(HintItem);

	// Aktif Telsiz Mesajı Bandı
	if (Firefighter->RadioMessageTimer > 0.0f && !Firefighter->LastRadioMessage.IsEmpty())
	{
		const float RadW = 680.0f;
		const float RadH = 38.0f;
		const float RadX = (Canvas->SizeX - RadW) * 0.5f;
		const float RadY = 76.0f;
		DrawTacticalPanel(RadX, RadY, RadW, RadH, FLinearColor(0.08f, 0.30f, 0.16f, 0.95f), FLinearColor(0.25f, 0.95f, 0.45f, 1.0f));
		FCanvasTextItem RadItem(FVector2D(RadX + 14.0f, RadY + 10.0f), FText::FromString(Firefighter->LastRadioMessage), SmallFont, FLinearColor(0.55f, 1.0f, 0.65f));
		Canvas->DrawItem(RadItem);
	}
}

void AFireSimulationHUD::DrawThermalOverlay(AFirefighterCharacter* Firefighter)
{
	if (!Canvas || !GetWorld() || !Firefighter) return;

	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;
	if (!SmallFont) return;

	// Termal kamera vizör çerçevesi (mavi-mor termal ton kenar çizgileri)
	const FLinearColor FrameCol(0.15f, 0.85f, 1.0f, 0.75f);
	DrawRect(FrameCol, 18.0f, 18.0f, Canvas->SizeX - 36.0f, 2.0f);
	DrawRect(FrameCol, 18.0f, Canvas->SizeY - 20.0f, Canvas->SizeX - 36.0f, 2.0f);

	const FString Banner = TEXT("📡 TERMAL KAMERA (FLIR MODU) — ISI İMZALARI AKTİF [N / 3: KAPAT]");
	FCanvasTextItem BanItem(FVector2D((Canvas->SizeX * 0.5f) - 210.0f, 26.0f), FText::FromString(Banner), SmallFont, FLinearColor(0.35f, 0.95f, 1.0f));
	Canvas->DrawItem(BanItem);

	// Duman içinden aktif yangın ısı odaklarını ekrana yansıt
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		if (It->IsExtinguished()) continue;
		const float DistM = FVector::Dist(Firefighter->GetActorLocation(), It->GetActorLocation()) * 0.01f;
		if (DistM > 30.0f) continue;

		const FVector ScreenPos = Canvas->Project(It->GetActorLocation() + FVector(0, 0, 50.0f));
		if (ScreenPos.Z > 0.0f)
		{
			DrawRect(FLinearColor(1.0f, 0.35f, 0.05f, 0.85f), ScreenPos.X - 8.0f, ScreenPos.Y - 8.0f, 16.0f, 16.0f);
			const FString Tag = FString::Printf(TEXT("🔥 %.0f°C (%.1fm)"), It->TemperatureCelsius, DistM);
			FCanvasTextItem TagItem(FVector2D(ScreenPos.X + 12.0f, ScreenPos.Y - 8.0f), FText::FromString(Tag), SmallFont, FLinearColor(1.0f, 0.65f, 0.15f));
			Canvas->DrawItem(TagItem);
		}
	}

	// Duman içinden kurtarılmamış sivillerin vücut ısısı imzalarını ekrana yansıt
	for (TActorIterator<ACivilianVictim> It(GetWorld()); It; ++It)
	{
		if (It->bIsRescued) continue;
		const float DistM = FVector::Dist(Firefighter->GetActorLocation(), It->GetActorLocation()) * 0.01f;
		if (DistM > 30.0f) continue;

		const FVector ScreenPos = Canvas->Project(It->GetActorLocation() + FVector(0, 0, 40.0f));
		if (ScreenPos.Z > 0.0f)
		{
			DrawRect(FLinearColor(1.0f, 0.95f, 0.25f, 0.90f), ScreenPos.X - 7.0f, ScreenPos.Y - 7.0f, 14.0f, 14.0f);
			const FString Tag = FString::Printf(TEXT("🧍 SİVİL [%s] 37°C (%.1fm)"), *It->GetTriageLabel(), DistM);
			FCanvasTextItem TagItem(FVector2D(ScreenPos.X + 12.0f, ScreenPos.Y - 8.0f), FText::FromString(Tag), SmallFont, FLinearColor(1.0f, 1.0f, 0.35f));
			Canvas->DrawItem(TagItem);
		}
	}
}

void AFireSimulationHUD::DrawAudioControls()
{
	if (!Canvas || !GetWorld()) return;

	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : SmallFont;
	if (!SmallFont) return;

	const float BoxW = 325.0f;
	const float BoxH = 120.0f;
	const float BoxX = Canvas->SizeX - BoxW - 30.0f;
	const float BoxY = 30.0f;

	// 1. Panel Gövdesi (Koyu cam arka plan)
	DrawRect(FLinearColor(0.015f, 0.035f, 0.06f, 0.90f), BoxX, BoxY, BoxW, BoxH);
	DrawRect(FLinearColor(0.2f, 0.85f, 1.0f, 0.9f), BoxX, BoxY, BoxW, 3.0f);

	const float MasterVol = UFireAudioHelper::GetMasterVolume();
	const bool bMuted = UFireAudioHelper::IsMuted();

	// 2. Başlık ve Yüzde
	const FString TitleStr = TEXT("🔊 SES AYARLARI (AUDIO CONTROL)");
	FCanvasTextItem TitleItem(FVector2D(BoxX + 14.0f, BoxY + 10.0f), FText::FromString(TitleStr), MedFont, FLinearColor(0.25f, 0.9f, 1.0f));
	Canvas->DrawItem(TitleItem);

	const FString VolText = bMuted ? TEXT("🔇 SES KAPALI (MUTED)") : FString::Printf(TEXT("Seviye: %%%.0f"), MasterVol * 100.0f);
	FCanvasTextItem VolItem(FVector2D(BoxX + BoxW - 145.0f, BoxY + 12.0f), FText::FromString(VolText), SmallFont, bMuted ? FLinearColor(1.0f, 0.35f, 0.35f) : FLinearColor(0.9f, 0.95f, 1.0f));
	Canvas->DrawItem(VolItem);

	// 3. Görsel Ses Barı
	const float BarX = BoxX + 15.0f;
	const float BarY = BoxY + 36.0f;
	const float BarW = BoxW - 30.0f;
	const float BarH = 8.0f;

	DrawRect(FLinearColor(0.08f, 0.12f, 0.16f, 0.85f), BarX, BarY, BarW, BarH);
	const float FillW = BarW * (bMuted ? 0.0f : MasterVol);
	DrawRect(bMuted ? FLinearColor(0.5f, 0.2f, 0.2f) : FLinearColor(0.2f, 0.88f, 0.45f), BarX, BarY, FillW, BarH);

	// 4. Etkileşimli Butonlar: [-] KIS, [+] AÇ, 🔇 MUTE
	APlayerController* PC = GetOwningPlayerController();
	float MouseX = 0.0f, MouseY = 0.0f;
	bool bClick = false;
	if (PC)
	{
		PC->GetMousePosition(MouseX, MouseY);
		bClick = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	}

	auto DrawButton = [&](float BX, float BY, float BW, float BH, const FString& Label, const FLinearColor& BaseColor, TFunction<void()> BtnAction)
	{
		const bool bHover = (MouseX >= BX && MouseX <= BX + BW && MouseY >= BY && MouseY <= BY + BH);
		const FLinearColor FillColor = bHover ? (BaseColor * 1.35f) : BaseColor;

		DrawRect(FillColor, BX, BY, BW, BH);
		const FLinearColor BorderCol = bHover ? FLinearColor::White : FLinearColor(1.0f, 1.0f, 1.0f, 0.35f);
		DrawRect(BorderCol, BX, BY, BW, 1.0f);
		DrawRect(BorderCol, BX, BY + BH - 1.0f, BW, 1.0f);
		DrawRect(BorderCol, BX, BY, 1.0f, BH);
		DrawRect(BorderCol, BX + BW - 1.0f, BY, 1.0f, BH);

		float TextW = 0.0f, TextH = 0.0f;
		Canvas->StrLen(SmallFont, Label, TextW, TextH);
		const float DrawTX = BX + (BW - TextW) * 0.5f;
		const float DrawTY = BY + (BH - TextH) * 0.5f;
		FCanvasTextItem BtnText(FVector2D(DrawTX, DrawTY), FText::FromString(Label), SmallFont, FLinearColor::White);
		Canvas->DrawItem(BtnText);

		if (bHover && bClick)
		{
			BtnAction();
		}
	};

	const float BtnY = BoxY + 54.0f;
	const float BtnH = 28.0f;

	DrawButton(BoxX + 15.0f, BtnY, 90.0f, BtnH, TEXT("[-] KIS (V)"), FLinearColor(0.12f, 0.28f, 0.45f, 0.95f), [&]() {
		UFireAudioHelper::AdjustMasterVolume(-0.1f, GetWorld());
	});

	DrawButton(BoxX + 112.0f, BtnY, 90.0f, BtnH, TEXT("[+] AÇ (B)"), FLinearColor(0.12f, 0.45f, 0.25f, 0.95f), [&]() {
		UFireAudioHelper::AdjustMasterVolume(+0.1f, GetWorld());
	});

	DrawButton(BoxX + 209.0f, BtnY, 101.0f, BtnH, bMuted ? TEXT("🔊 AÇ (M)") : TEXT("🔇 MUTE (M)"), bMuted ? FLinearColor(0.48f, 0.15f, 0.15f, 0.95f) : FLinearColor(0.24f, 0.26f, 0.32f, 0.95f), [&]() {
		UFireAudioHelper::ToggleMute(GetWorld());
	});

	// 5. Kısayol Hatırlatması
	const FString HintText = TEXT("Kısayollar: V / B (Kıs / Aç) | M (Sustur)");
	FCanvasTextItem HintItem(FVector2D(BoxX + 15.0f, BoxY + 94.0f), FText::FromString(HintText), SmallFont, FLinearColor(0.65f, 0.75f, 0.85f));
	Canvas->DrawItem(HintItem);
}

void AFireSimulationHUD::DrawInGameOverlay(AFireMissionManager* Manager)
{
	if (!Canvas || !Manager) return;

	UFont* LargeFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : LargeFont;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : MedFont;
	if (!MedFont) return;

	APlayerController* PC = GetOwningPlayerController();
	float MouseX = 0.0f, MouseY = 0.0f;
	bool bClick = false;
	if (PC)
	{
		PC->GetMousePosition(MouseX, MouseY);
		bClick = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	}

	AFirefighterCharacter* Firefighter = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));

	// 1. Yatakta Uyuma & Acil İhbar Bildirimi (Her senaryonun başlangıcı)
	if (Firefighter && Firefighter->bIsSleepingInBed)
	{
		const bool bAlarmOn = Manager->bIsDispatchActive;
		const float Pulse = 0.65f + 0.35f * FMath::Sin(GetWorld()->GetTimeSeconds() * 7.0f);
		const float BedBoxW = 780.0f;
		const float BedBoxH = 96.0f;
		const float BedBoxX = (Canvas->SizeX - BedBoxW) * 0.5f;
		const float BedBoxY = Canvas->SizeY * 0.38f;

		const FLinearColor BorderCol = bAlarmOn
			? FLinearColor(1.0f, 0.22f, 0.14f, Pulse)
			: FLinearColor(0.95f, 0.78f, 0.22f, 0.95f);

		DrawRect(FLinearColor(0.015f, 0.035f, 0.07f, 0.96f), BedBoxX, BedBoxY, BedBoxW, BedBoxH);
		DrawRect(BorderCol, BedBoxX, BedBoxY, BedBoxW, 3.5f);
		DrawRect(BorderCol, BedBoxX, BedBoxY + BedBoxH - 3.5f, BedBoxW, 3.5f);

		const FString BedTitle = bAlarmOn
			? TEXT("🚨 ACİL İHBAR GELDİ! YATAKTAN KALKMAK İÇİN [T] (veya SPACE) TUŞUNA BASIN!")
			: TEXT("🛌 İTFAİYE NÖBET ODASI — İHBAR BEKLENİYOR... (KALKMAK İÇİN [T])");
		const FString BedSub = bAlarmOn && !Manager->ActiveDispatchMessage.IsEmpty()
			? Manager->ActiveDispatchMessage
			: TEXT("Alarm çaldığında yataktan kalkıp itfaiye direğinden [F] ile garaja inin ve araca binin.");

		float TW1 = 0, TH1 = 0;
		Canvas->StrLen(MedFont, BedTitle, TW1, TH1);
		FCanvasTextItem BedItem(FVector2D(BedBoxX + (BedBoxW - TW1) * 0.5f, BedBoxY + 16.0f), FText::FromString(BedTitle), MedFont,
			bAlarmOn ? FLinearColor(1.0f, 0.88f, 0.25f) : FLinearColor(0.85f, 0.95f, 1.0f));
		Canvas->DrawItem(BedItem);

		float TW2 = 0, TH2 = 0;
		Canvas->StrLen(SmallFont, BedSub, TW2, TH2);
		FCanvasTextItem SubItem(FVector2D(BedBoxX + (BedBoxW - TW2) * 0.5f, BedBoxY + 56.0f), FText::FromString(BedSub), SmallFont, FLinearColor(0.85f, 0.92f, 0.98f));
		Canvas->DrawItem(SubItem);
	}

	// 2. Canlı Süre ve Kompakt Üst Görev Çubuğu (Daima Sol Üstte)
	const int32 RemainingSeconds = FMath::Max(0, FMath::RoundToInt(Manager->MaxMissionTime - Manager->ElapsedTime));
	const int32 Mins = RemainingSeconds / 60;
	const int32 Secs = RemainingSeconds % 60;
	const FLinearColor TimerCol = (RemainingSeconds <= 60) ? FLinearColor(1.0f, 0.25f, 0.25f) : ((RemainingSeconds <= 120) ? FLinearColor(1.0f, 0.85f, 0.2f) : FLinearColor(0.3f, 0.95f, 0.5f));
	const float OxygenVal = Firefighter ? Firefighter->OxygenPercent : 100.0f;

	const float TopBarW = 680.0f;
	const float TopBarH = 42.0f;
	const float TopBarX = 28.0f;
	const float TopBarY = 22.0f;

	const bool bHoverTopBar = (MouseX >= TopBarX && MouseX <= TopBarX + TopBarW && MouseY >= TopBarY && MouseY <= TopBarY + TopBarH);
	DrawTacticalPanel(TopBarX, TopBarY, TopBarW, TopBarH,
		FLinearColor(0.07f, 0.20f, 0.36f, 0.96f),
		bIsMissionPanelExpanded ? FLinearColor(0.22f, 0.95f, 0.48f, 1.0f) : FLinearColor(0.95f, 0.32f, 0.14f, 1.0f));
	if (bHoverTopBar)
	{
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.08f), TopBarX + 2.0f, TopBarY + 2.0f, TopBarW - 4.0f, TopBarH - 4.0f);
	}

	if (bHoverTopBar && bClick)
	{
		ToggleMissionPanel();
	}

	const FString CompactStr = FString::Printf(
		TEXT("[TAB] %s | SURE: %02d:%02d | SKOR: %d | YANGIN: %d/%d | SIVIL: %d/%d"),
		*Manager->GetScenarioDisplayName(),
		Mins, Secs, Manager->TotalScore, Manager->ExtinguishedFires, Manager->TotalFires, Manager->RescuedCivilians, Manager->TotalCivilians
	);
	FCanvasTextItem CompactItem(FVector2D(TopBarX + 16.0f, TopBarY + 10.0f), FText::FromString(CompactStr), SmallFont, FLinearColor(0.92f, 0.97f, 1.0f));
	Canvas->DrawItem(CompactItem);

	// 3. Genişletilmiş Görev Penceresi (TAB Tuşuna Basılınca Açılır)
	if (bIsMissionPanelExpanded)
	{
		const float BoxW = 540.0f;
		const float BoxH = 390.0f;
		const float BoxX = 30.0f;
		const float BoxY = 70.0f;

		// Yarı şeffaf cam panel gövdesi
		DrawRect(FLinearColor(0.015f, 0.035f, 0.065f, 0.96f), BoxX, BoxY, BoxW, BoxH);
		DrawRect(FLinearColor(0.2f, 0.85f, 1.0f, 1.0f), BoxX, BoxY, BoxW, 3.0f);
		DrawRect(FLinearColor(0.2f, 0.85f, 1.0f, 0.4f), BoxX, BoxY + BoxH - 1.0f, BoxW, 1.0f);
		DrawRect(FLinearColor(0.2f, 0.85f, 1.0f, 0.4f), BoxX, BoxY, 1.0f, BoxH);
		DrawRect(FLinearColor(0.2f, 0.85f, 1.0f, 0.4f), BoxX + BoxW - 1.0f, BoxY, 1.0f, BoxH);

		// Başlık Şeridi
		DrawRect(FLinearColor(0.06f, 0.18f, 0.28f, 0.95f), BoxX + 2.0f, BoxY + 2.0f, BoxW - 4.0f, 38.0f);
		const FString HeaderStr = TEXT("📋 OPERASYON GÖREV LİSTESİ [Kapatmak için TAB]");
		FCanvasTextItem HeaderItem(FVector2D(BoxX + 16.0f, BoxY + 10.0f), FText::FromString(HeaderStr), MedFont, FLinearColor(0.25f, 0.95f, 1.0f));
		Canvas->DrawItem(HeaderItem);

		// Kalan Süre ve Canlı Süre Barı
		const FString TimeStr = FString::Printf(TEXT("⏱️ Kalan Görev Süresi : %02d:%02d / 04:00"), Mins, Secs);
		FCanvasTextItem TimeItem(FVector2D(BoxX + 18.0f, BoxY + 52.0f), FText::FromString(TimeStr), MedFont, TimerCol);
		Canvas->DrawItem(TimeItem);

		const float TimeBarW = BoxW - 36.0f;
		const float TimeBarH = 6.0f;
		DrawRect(FLinearColor(0.1f, 0.14f, 0.18f, 0.85f), BoxX + 18.0f, BoxY + 76.0f, TimeBarW, TimeBarH);
		const float TimeRatio = FMath::Clamp((float)RemainingSeconds / Manager->MaxMissionTime, 0.0f, 1.0f);
		DrawRect(TimerCol, BoxX + 18.0f, BoxY + 76.0f, TimeBarW * TimeRatio, TimeBarH);

		// Görev Maddeleri Listesi
		auto DrawTaskRow = [&](float RowY, const FString& Icon, const FString& TaskName, const FString& StatusStr, const FLinearColor& StatColor)
		{
			FCanvasTextItem TaskItem(FVector2D(BoxX + 18.0f, RowY), FText::FromString(Icon + TEXT(" ") + TaskName), SmallFont, FLinearColor(0.9f, 0.95f, 1.0f));
			Canvas->DrawItem(TaskItem);

			float SW = 0, SH = 0;
			Canvas->StrLen(SmallFont, StatusStr, SW, SH);
			FCanvasTextItem StatItem(FVector2D(BoxX + BoxW - SW - 20.0f, RowY), FText::FromString(StatusStr), SmallFont, StatColor);
			Canvas->DrawItem(StatItem);
		};

		const float ExtPct = Manager->GetExtinguishPercentage();
		DrawTaskRow(BoxY + 96.0f, TEXT("🔥"), TEXT("Yangın Odakları:"),
			FString::Printf(TEXT("%d / %d Söndürüldü (%%%.0f)"), Manager->ExtinguishedFires, Manager->TotalFires, ExtPct),
			(Manager->ExtinguishedFires >= Manager->TotalFires && Manager->TotalFires > 0) ? FLinearColor(0.2f, 0.95f, 0.45f) : FLinearColor(1.0f, 0.75f, 0.2f));

		const float SmokePct = Manager->GetSmokePercentage();
		DrawTaskRow(BoxY + 128.0f, TEXT("💨"), TEXT("Ev Duman Seviyesi:"),
			(SmokePct <= 0.01f) ? TEXT("✅ %0 (Tamamen Tahliye Edildi)") : FString::Printf(TEXT("%%%.0f (Ateş söndükçe azalır)"), SmokePct),
			(SmokePct <= 0.01f) ? FLinearColor(0.2f, 0.95f, 0.45f) : FLinearColor(1.0f, 0.85f, 0.25f));

		DrawTaskRow(BoxY + 160.0f, TEXT("🚑"), TEXT("Mahsur Kazazedeler:"),
			FString::Printf(TEXT("%d / %d Ambulansa Ulaştırıldı"), Manager->RescuedCivilians, Manager->TotalCivilians),
			(Manager->RescuedCivilians >= Manager->TotalCivilians && Manager->TotalCivilians > 0) ? FLinearColor(0.2f, 0.95f, 0.45f) : FLinearColor(1.0f, 0.4f, 0.4f));

		DrawTaskRow(BoxY + 192.0f, TEXT("⚡"), TEXT("Ana Elektrik Şalteri:"),
			Manager->bElectricCut ? TEXT("✅ Kesildi (Elektrik Güvenli)") : TEXT("⚠️ AÇIK (Giriş holünde kesin)"),
			Manager->bElectricCut ? FLinearColor(0.2f, 0.95f, 0.45f) : FLinearColor(1.0f, 0.85f, 0.25f));

		DrawTaskRow(BoxY + 224.0f, TEXT("🎛️"), TEXT("Ana Doğalgaz Vanası:"),
			Manager->bGasCut ? TEXT("✅ Kapatıldı (Patlama Riski Yok)") : TEXT("⚠️ AÇIK (Mutfakta kapatın)"),
			Manager->bGasCut ? FLinearColor(0.2f, 0.95f, 0.45f) : FLinearColor(1.0f, 0.85f, 0.25f));

		// Teçhizat ve Oksijen Durumu (İlk Yardım Çantası kaldırıldı — İtfaiye Aracı Hortumu gösterilir)
		const FString HoseStatus = (Firefighter && Firefighter->bHasTruckHose)
			? (Firefighter->bHoseValveOpen ? TEXT("BAGLI — VANA ACIK (TAZYIKLI)") : TEXT("BAGLI — [R] Vana Ac"))
			: TEXT("Arac makarasindan [R] ile cekin");
		DrawTaskRow(BoxY + 256.0f, TEXT("💧"), TEXT("İtfaiye Aracı Hortumu:"), HoseStatus,
			(Firefighter && Firefighter->bHasTruckHose) ? FLinearColor(0.2f, 0.95f, 0.45f) : FLinearColor(0.35f, 0.85f, 1.0f));

		const float ExtCap = (Firefighter && Firefighter->EquippedExtinguisher) ? Firefighter->EquippedExtinguisher->CurrentCapacity : 100.0f;
		DrawTaskRow(BoxY + 288.0f, TEXT("🚒"), TEXT("Su Tankı / Basınç:"),
			FString::Printf(TEXT("%%%.0f [R: Hortum / Vana]"), FMath::Clamp(ExtCap, 0.0f, 100.0f)),
			(ExtCap < 20.0f) ? FLinearColor(1.0f, 0.3f, 0.3f) : FLinearColor(0.2f, 0.95f, 0.5f));

		DrawTaskRow(BoxY + 320.0f, TEXT("🫁"), TEXT("SCBA Oksijen Rezervi:"),
			FString::Printf(TEXT("%%%.0f"), OxygenVal),
			(OxygenVal < 30.0f) ? FLinearColor(1.0f, 0.25f, 0.25f) : FLinearColor(0.25f, 0.9f, 1.0f));

		// Kapat butonu
		const float CloseBtnW = 140.0f;
		const float CloseBtnH = 26.0f;
		const float CloseBtnX = BoxX + (BoxW - CloseBtnW) * 0.5f;
		const float CloseBtnY = BoxY + BoxH - 34.0f;
		const bool bHoverClose = (MouseX >= CloseBtnX && MouseX <= CloseBtnX + CloseBtnW && MouseY >= CloseBtnY && MouseY <= CloseBtnY + CloseBtnH);

		DrawRect(bHoverClose ? FLinearColor(0.15f, 0.35f, 0.55f, 0.95f) : FLinearColor(0.08f, 0.18f, 0.28f, 0.90f), CloseBtnX, CloseBtnY, CloseBtnW, CloseBtnH);
		DrawRect(FLinearColor(0.3f, 0.85f, 1.0f, 0.7f), CloseBtnX, CloseBtnY, CloseBtnW, 1.0f);
		DrawRect(FLinearColor(0.3f, 0.85f, 1.0f, 0.7f), CloseBtnX, CloseBtnY + CloseBtnH - 1.0f, CloseBtnW, 1.0f);

		FCanvasTextItem CloseTxt(FVector2D(CloseBtnX + 22.0f, CloseBtnY + 5.0f), FText::FromString(TEXT("KAPAT [TAB]")), SmallFont, FLinearColor::White);
		Canvas->DrawItem(CloseTxt);

		if (bHoverClose && bClick)
		{
			ToggleMissionPanel();
		}
	}

	// 4. Yakındaki Etkileşim İpucu
	FString NearbyInteractionText = TEXT("");
	if (Firefighter && !Firefighter->bIsSleepingInBed)
	{
		const FVector FPos = Firefighter->GetActorLocation();

		// İtfaiye Kayma Borusu
		for (TActorIterator<AFireStationPole> PoleIt(GetWorld()); PoleIt; ++PoleIt)
		{
			if (FVector::Dist2D(FPos, PoleIt->GetActorLocation()) < 350.0f && FPos.Z > 200.0f)
			{
				NearbyInteractionText = TEXT("👉 [F] İTFAİYE BORUSUNDAN AŞAĞI KAY (GARAJA İNİŞ)");
				break;
			}
		}

		// İtfaiye Aracı
		if (NearbyInteractionText.IsEmpty())
		{
			for (TActorIterator<AFireTruckVehicle> TruckIt(GetWorld()); TruckIt; ++TruckIt)
			{
				AFireTruckVehicle* Truck = *TruckIt;
				float DistToTruck = FVector::Dist(FPos, Truck->GetActorLocation());
				if (Truck->AttachedUserTruck)
				{
					DistToTruck = FMath::Min(DistToTruck, FVector::Dist(FPos, Truck->AttachedUserTruck->GetActorLocation()));
				}

				if (DistToTruck < 600.0f)
				{
					NearbyInteractionText = TEXT("[E] ITFAIYE ARACINA BIN (SURUS)");
					break;
				}
			}
		}
	}

	if (!NearbyInteractionText.IsEmpty())
	{
		const float PromptW = 560.0f;
		const float PromptH = 42.0f;
		const float PromptX = (Canvas->SizeX - PromptW) * 0.5f;
		const float PromptY = Canvas->SizeY - 120.0f;

		DrawRect(FLinearColor(0.015f, 0.04f, 0.08f, 0.95f), PromptX, PromptY, PromptW, PromptH);
		DrawRect(FLinearColor(1.0f, 0.85f, 0.2f, 1.0f), PromptX, PromptY, PromptW, 2.5f);

		float TextW = 0.0f, TextH = 0.0f;
		Canvas->StrLen(MedFont, NearbyInteractionText, TextW, TextH);
		FCanvasTextItem PromptItem(FVector2D(PromptX + (PromptW - TextW) * 0.5f, PromptY + 10.0f), FText::FromString(NearbyInteractionText), MedFont, FLinearColor(1.0f, 0.95f, 0.3f));
		Canvas->DrawItem(PromptItem);
	}
}


void AFireSimulationHUD::DrawCenteredVictoryScreen(AFireMissionManager* Manager)
{
	if (!Canvas || !Manager) return;

	APlayerController* PC = GetOwningPlayerController();
	float MouseX = 0.0f, MouseY = 0.0f;
	bool bClick = false;
	if (PC)
	{
		PC->bShowMouseCursor = true;
		PC->GetMousePosition(MouseX, MouseY);
		bClick = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);

		// ESC veya Enter ile de çıkış yapılabilir
		if (PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::Enter))
		{
			UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
			return;
		}
	}

	UFont* LargeFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : LargeFont;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : MedFont;
	if (!MedFont) return;

	// Ekranın tam ortasında 860x540 piksel boyutunda şık zafer paneli
	const float BoxW = 860.0f;
	const float BoxH = 540.0f;
	const float BoxX = (Canvas->SizeX - BoxW) * 0.5f;
	const float BoxY = (Canvas->SizeY - BoxH) * 0.5f;

	// 1. Ekran karartma arka planı
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.78f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);

	// 2. Ana panel gövdesi
	DrawRect(FLinearColor(0.02f, 0.05f, 0.08f, 0.98f), BoxX, BoxY, BoxW, BoxH);

	// 3. Parlak zümrüt yeşili dış çerçeve
	const FLinearColor BorderColor = FLinearColor(0.1f, 0.95f, 0.45f, 1.0f);
	DrawRect(BorderColor, BoxX, BoxY, BoxW, 4.0f);
	DrawRect(BorderColor, BoxX, BoxY + BoxH - 4.0f, BoxW, 4.0f);
	DrawRect(BorderColor, BoxX, BoxY, 4.0f, BoxH);
	DrawRect(BorderColor, BoxX + BoxW - 4.0f, BoxY, 4.0f, BoxH);

	// 4. Tepe şerit başlık arka planı
	DrawRect(FLinearColor(0.06f, 0.45f, 0.22f, 0.90f), BoxX + 4.0f, BoxY + 4.0f, BoxW - 8.0f, 74.0f);

	auto DrawCenteredText = [&](UFont* Font, const FString& Text, float Y, const FLinearColor& Color, float Scale = 1.0f) {
		if (!Font) return;
		float TextW = 0.0f, TextH = 0.0f;
		Canvas->StrLen(Font, Text, TextW, TextH);
		const float DrawX = BoxX + (BoxW - (TextW * Scale)) * 0.5f;
		FCanvasTextItem TextItem(FVector2D(DrawX, Y), FText::FromString(Text), Font, Color);
		TextItem.Scale = FVector2D(Scale, Scale);
		Canvas->DrawItem(TextItem);
	};

	const int32 TotalSeconds = FMath::RoundToInt(Manager->ElapsedTime);
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;
	const int32 RemSec = FMath::Max(0, FMath::RoundToInt(Manager->MaxMissionTime - Manager->ElapsedTime));

	// Başlık ve Alt Başlık
	DrawCenteredText(LargeFont, TEXT("🎉 TEBRİKLER! GÖREVLER ZAMANINDA TAMAMLANDI! 🎉"), BoxY + 18.0f, FLinearColor(1.0f, 0.95f, 0.25f), 1.15f);
	DrawCenteredText(MedFont, TEXT("Yangınlar söndürüldü, tehlikeler kesildi, tüm canlar ve malzemeler ambulansa ulaştırıldı!"), BoxY + 86.0f, FLinearColor(0.9f, 0.98f, 0.95f), 1.0f);

	// İstatistik & Görev Kartı
	DrawRect(FLinearColor(0.04f, 0.09f, 0.14f, 0.92f), BoxX + 35.0f, BoxY + 115.0f, BoxW - 70.0f, 250.0f);
	DrawRect(FLinearColor(0.15f, 0.45f, 0.6f, 0.7f), BoxX + 35.0f, BoxY + 115.0f, BoxW - 70.0f, 2.0f);
	DrawRect(FLinearColor(0.15f, 0.45f, 0.6f, 0.7f), BoxX + 35.0f, BoxY + 365.0f, BoxW - 70.0f, 2.0f);

	DrawCenteredText(MedFont, FString::Printf(TEXT("🔥 Söndürülen Yangın Odakları      : %d / %d  [%%100 BAŞARI]"), Manager->ExtinguishedFires, Manager->TotalFires), BoxY + 128.0f, FLinearColor(1.0f, 0.75f, 0.2f), 1.0f);
	DrawCenteredText(MedFont, TEXT("💨 Ev İçi Duman Seviyesi          : %0  [TAMAMEN TAHLİYE EDİLDİ]"), BoxY + 160.0f, FLinearColor(0.25f, 1.0f, 0.55f), 1.0f);
	DrawCenteredText(MedFont, FString::Printf(TEXT("🚑 Kurtarılan Kazazedeler         : %d / %d  [AMBULANSTA GÜVENDE]"), Manager->RescuedCivilians, Manager->TotalCivilians), BoxY + 192.0f, FLinearColor(0.2f, 0.95f, 0.5f), 1.0f);
	DrawCenteredText(MedFont, TEXT("⚡ Ana Elektrik Şalteri           : [KESİLDİ - ELEKTRİK GÜVENLİĞİ SAĞLANDI]"), BoxY + 224.0f, FLinearColor(0.3f, 0.95f, 1.0f), 1.0f);
	DrawCenteredText(MedFont, TEXT("🎛️ Ana Doğalgaz Vanası            : [KAPATILDI - PATLAMA RİSKİ ÖNLENDİ]"), BoxY + 256.0f, FLinearColor(0.3f, 0.95f, 1.0f), 1.0f);
	DrawCenteredText(MedFont, FString::Printf(TEXT("⏱️ Operasyon Süresi               : %02d:%02d (Kalan Süre: %02d:%02d)"), Minutes, Seconds, RemSec / 60, RemSec % 60), BoxY + 292.0f, FLinearColor(0.35f, 0.95f, 0.5f), 1.0f);

	const FString WildlifeAndSeqStr = (Manager->TotalForestAnimals > 0)
		? FString::Printf(TEXT("🦌 Orman Hayvanları: %d Kurtarıldı / %d Kayıp  |  Sıra Bonusu: +%d  |  Hata: %d"),
			Manager->RescuedForestAnimals, Manager->LostForestAnimals, Manager->ProperSequenceBonusEarned,
			Manager->SequenceViolationCount + Manager->WrongAgentMistakeCount)
		: FString::Printf(TEXT("📋 Öncelik Sırası Bonusu: +%d  |  Sıra İhlali: %d  |  Yanlış Madde: %d  |  İpucu: %d"),
			Manager->ProperSequenceBonusEarned, Manager->SequenceViolationCount, Manager->WrongAgentMistakeCount, Manager->HintsUsedCount);
	DrawCenteredText(SmallFont, WildlifeAndSeqStr, BoxY + 332.0f, FLinearColor(0.82f, 0.94f, 1.0f), 1.0f);

	// Kutlama ve Skor Mesajı
	DrawCenteredText(MedFont, FString::Printf(TEXT("🏆 TOPLAM SKOR: %d  |  DERECE: %s  |  SENARYO: %s"),
		Manager->TotalScore, *Manager->GetScoreGrade(), *Manager->GetScenarioDisplayName()),
		BoxY + 382.0f, FLinearColor(1.0f, 0.88f, 0.3f), 1.0f);
	DrawCenteredText(SmallFont, TEXT("Ev, içindeki tüm canlar ve çevre binalar itfaiye ekipleri sayesinde kurtarıldı."), BoxY + 418.0f, FLinearColor(0.85f, 0.9f, 0.95f), 0.95f);

	// Etkileşimli Buton Çizici
	auto DrawActionButton = [&](float BX, float BY, float BW, float BH, const FString& Label, const FLinearColor& BaseColor, TFunction<void()> Action)
	{
		const bool bHover = (MouseX >= BX && MouseX <= BX + BW && MouseY >= BY && MouseY <= BY + BH);
		const FLinearColor Fill = bHover ? (BaseColor * 1.35f) : BaseColor;
		DrawRect(Fill, BX, BY, BW, BH);

		const FLinearColor Border = bHover ? FLinearColor::White : FLinearColor(1.0f, 1.0f, 1.0f, 0.45f);
		DrawRect(Border, BX, BY, BW, 2.0f);
		DrawRect(Border, BX, BY + BH - 2.0f, BW, 2.0f);
		DrawRect(Border, BX, BY, 2.0f, BH);
		DrawRect(Border, BX + BW - 2.0f, BY, 2.0f, BH);

		float TW = 0.0f, TH = 0.0f;
		Canvas->StrLen(MedFont, Label, TW, TH);
		FCanvasTextItem Txt(FVector2D(BX + (BW - TW) * 0.5f, BY + (BH - TH) * 0.5f), FText::FromString(Label), MedFont, FLinearColor::White);
		Canvas->DrawItem(Txt);

		if (bHover && bClick)
		{
			Action();
		}
	};

	// 5. Simülasyondan Çıkış Butonu (Kullanıcı İsteği) & Yeniden Başlat Butonu
	const float BtnY = BoxY + 456.0f;
	const float BtnH = 50.0f;

	// Buton 1: Ana Menü / Senaryo Seç
	DrawActionButton(BoxX + 90.0f, BtnY, 300.0f, BtnH, TEXT("ANA MENU / SENARYO SEC"), FLinearColor(0.12f, 0.35f, 0.55f, 0.95f), [&]() {
		if (UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance()))
		{
			GI->ReturnToMainMenu();
		}
		else
		{
			UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson")));
		}
	});

	// Buton 2: SİMÜLASYONDAN ÇIKIŞ BUTONU
	DrawActionButton(BoxX + 410.0f, BtnY, 360.0f, BtnH, TEXT("🚪 SİMÜLASYONDAN ÇIKIŞ"), FLinearColor(0.65f, 0.15f, 0.15f, 0.95f), [&]() {
		UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
	});
}

void AFireSimulationHUD::DrawCenteredDefeatScreen(AFireMissionManager* Manager)
{
	if (!Canvas || !Manager) return;
	EnsureUITexturesLoaded();

	APlayerController* PC = GetOwningPlayerController();
	float MouseX = 0.0f, MouseY = 0.0f;
	bool bClick = false;
	if (PC)
	{
		PC->bShowMouseCursor = true;
		PC->GetMousePosition(MouseX, MouseY);
		bClick = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);

		// [R] veya [ENTER] ile mevcut senaryoyu hemen yeniden başlat!
		if (PC->WasInputKeyJustPressed(EKeys::R) || PC->WasInputKeyJustPressed(EKeys::Enter))
		{
			Manager->RestartCurrentScenario();
			return;
		}
	}

	UFont* LargeFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : LargeFont;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : MedFont;
	if (!MedFont) return;

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	const float BoxW = FMath::Min(840.0f, W - 80.0f);
	const float BoxH = 490.0f;
	const float BoxX = (W - BoxW) * 0.5f;
	const float BoxY = (H - BoxH) * 0.5f;

	DrawRect(FLinearColor(0.01f, 0.01f, 0.015f, 0.86f), 0.0f, 0.0f, W, H);
	DrawTacticalPanel(BoxX, BoxY, BoxW, BoxH,
		FLinearColor(0.58f, 0.08f, 0.07f, 0.98f),
		FLinearColor(1.0f, 0.25f, 0.18f, 1.0f),
		TEXT("112 ACIL DURUM RAPORU  —  OPERASYON BASARISIZ"), 36.0f);

	auto DrawCenteredText = [&](UFont* Font, const FString& Text, float Y, const FLinearColor& Color, float Scale = 1.0f) {
		if (!Font) return;
		float TextW = 0.0f, TextH = 0.0f;
		Canvas->StrLen(Font, Text, TextW, TextH);
		const float DrawX = BoxX + (BoxW - (TextW * Scale)) * 0.5f;
		FCanvasTextItem TextItem(FVector2D(DrawX, Y), FText::FromString(Text), Font, Color);
		TextItem.Scale = FVector2D(Scale, Scale);
		Canvas->DrawItem(TextItem);
	};

	DrawCenteredText(LargeFont, TEXT("OPERASYON BASARISIZ OLDU"), BoxY + 54.0f, FLinearColor(1.0f, 0.28f, 0.24f), 1.3f);
	DrawCenteredText(MedFont, Manager->FailureReason.IsEmpty() ? TEXT("Saglik/oksijen tukendi veya gorev suresi doldu!") : Manager->FailureReason, BoxY + 106.0f, FLinearColor(1.0f, 0.88f, 0.82f), 1.0f);

	// İstatistik Kartı
	DrawTacticalPanel(BoxX + 36.0f, BoxY + 146.0f, BoxW - 72.0f, 185.0f,
		FLinearColor(0.16f, 0.04f, 0.04f, 0.94f),
		FLinearColor(0.95f, 0.45f, 0.18f, 0.9f));
	DrawCenteredText(MedFont, FString::Printf(TEXT("Sondurulen Yanginlar : %d / %d"), Manager->ExtinguishedFires, Manager->TotalFires), BoxY + 168.0f, FLinearColor(1.0f, 0.78f, 0.25f), 1.0f);
	DrawCenteredText(MedFont, FString::Printf(TEXT("Kurtarilan Siviller  : %d / %d"), Manager->RescuedCivilians, Manager->TotalCivilians), BoxY + 204.0f, FLinearColor(0.92f, 0.96f, 1.0f), 1.0f);
	DrawCenteredText(MedFont, FString::Printf(TEXT("Senaryo : %s  |  Skor : %d"), *Manager->GetScenarioDisplayName(), Manager->TotalScore), BoxY + 240.0f, FLinearColor(0.55f, 0.88f, 1.0f), 0.95f);
	DrawCenteredText(SmallFont, TEXT("Ipucu: Duman altinda [Ctrl] ile egilin, yanginlara guvenli mesafeden hortum tutun."), BoxY + 286.0f, FLinearColor(0.78f, 0.82f, 0.88f), 0.95f);

	auto DrawDefeatBtn = [&](float BX, float BY, float BW, float BH, UTexture2D* BtnTex, const FString& Label, const FLinearColor& FallbackCol, TFunction<void()> Action)
	{
		const bool bHover = (MouseX >= BX && MouseX <= BX + BW && MouseY >= BY && MouseY <= BY + BH);
		if (BtnTex)
		{
			DrawUITexture(BtnTex, BX, BY, BW, BH, bHover ? FLinearColor(1.22f, 1.22f, 1.22f, 1.0f) : FLinearColor::White);
		}
		else
		{
			DrawRect(bHover ? (FallbackCol * 1.3f) : FallbackCol, BX, BY, BW, BH);
		}
		float TW = 0.0f, TH = 0.0f;
		Canvas->StrLen(MedFont, Label, TW, TH);
		FCanvasTextItem Txt(FVector2D(BX + (BtnTex ? 58.0f : (BW - TW) * 0.5f), BY + (BH - TH) * 0.5f), FText::FromString(Label), MedFont, FLinearColor::White);
		Canvas->DrawItem(Txt);
		if (bHover && bClick) Action();
	};

	const float BtnY = BoxY + 368.0f;
	const float BtnW = 242.0f;
	const float BtnH = 62.0f;
	const float Gap = 18.0f;
	const float StartX = BoxX + (BoxW - (BtnW * 3.0f + Gap * 2.0f)) * 0.5f;

	// 1. YENİDEN BAŞLA (Mevcut senaryoyu sıfırdan yeniden açar!)
	DrawDefeatBtn(StartX, BtnY, BtnW, BtnH, TexBtnGreen, TEXT("YENIDEN BASLA [R]"), FLinearColor(0.12f, 0.48f, 0.24f, 0.95f), [&]() {
		Manager->RestartCurrentScenario();
	});

	// 2. ANA MENÜ
	DrawDefeatBtn(StartX + BtnW + Gap, BtnY, BtnW, BtnH, TexBtnNavy, TEXT("ANA MENU"), FLinearColor(0.12f, 0.30f, 0.55f, 0.95f), [&]() {
		UGameplayStatics::SetGamePaused(GetWorld(), false);
		if (UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance()))
		{
			GI->ReturnToMainMenu();
		}
		else
		{
			UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("/Game/FireSimulation/Levels/Lvl_MainMenu")));
		}
	});

	// 3. ÇIKIŞ
	DrawDefeatBtn(StartX + (BtnW + Gap) * 2.0f, BtnY, BtnW, BtnH, TexBtnRed, TEXT("CIKIS"), FLinearColor(0.58f, 0.14f, 0.14f, 0.95f), [&]() {
		UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
	});
}

void AFireSimulationHUD::DrawPriorityAndGuidanceOverlay(AFireMissionManager* Manager)
{
	if (!Canvas || !Manager || !GetWorld()) return;

	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : SmallFont;
	if (!SmallFont) return;

	// 1. ÖNCELİK SIRASI GÖREV PANELİ (Genişletilmiş panel kapalıyken sol üstte kompakt öncelik listesi)
	const int32 StepCount = Manager->GetPriorityStepCount();
	if (!bIsMissionPanelExpanded && StepCount > 0)
	{
		const float PW = 400.0f;
		const float RowH = 22.0f;
		const float PH = 54.0f + (StepCount * RowH);
		const float PX = 42.0f;
		const float PY = 74.0f;

		DrawTacticalPanel(PX, PY, PW, PH,
			FLinearColor(0.06f, 0.16f, 0.28f, 0.94f),
			FLinearColor(0.25f, 0.85f, 1.0f, 1.0f),
			FString::Printf(TEXT("ONCELIK SIRASI  |  [J] %s"), *Manager->GetGuidanceLevelLabel()), 24.0f);

		for (int32 i = 0; i < StepCount; ++i)
		{
			FString Title, LocHint;
			bool bDone = false, bActive = false, bViolated = false;
			if (!Manager->GetPriorityStepInfo(i, Title, LocHint, bDone, bActive, bViolated))
			{
				continue;
			}

			const float RY = PY + 30.0f + (i * RowH);
			if (bActive)
			{
				DrawRect(FLinearColor(0.14f, 0.34f, 0.52f, 0.72f), PX + 5.0f, RY - 2.0f, PW - 10.0f, RowH);
				DrawRect(FLinearColor(1.0f, 0.78f, 0.18f, 1.0f), PX + 5.0f, RY - 2.0f, 4.0f, RowH);
			}

			const FString Prefix = bDone ? TEXT("[OK]") : (bActive ? TEXT("[>>]") : TEXT("[  ]"));
			const FLinearColor RowCol = bDone
				? FLinearColor(0.30f, 0.95f, 0.50f)
				: (bActive ? FLinearColor(1.0f, 0.92f, 0.42f) : (bViolated ? FLinearColor(1.0f, 0.40f, 0.30f) : FLinearColor(0.65f, 0.74f, 0.82f)));

			FCanvasTextItem StepItem(FVector2D(PX + 14.0f, RY), FText::FromString(FString::Printf(TEXT("%s %s"), *Prefix, *Title)), SmallFont, RowCol);
			Canvas->DrawItem(StepItem);
		}

		// Alt özet şeridi: Doğru Sıra Bonusu & Hatalar
		const float FootY = PY + PH - 20.0f;
		const FString FootStr = FString::Printf(TEXT("Sira Bonusu: +%d  |  Ihlal: %d  |  Yanlis Madde: %d"),
			Manager->ProperSequenceBonusEarned, Manager->SequenceViolationCount, Manager->WrongAgentMistakeCount);
		FCanvasTextItem FootItem(FVector2D(PX + 14.0f, FootY), FText::FromString(FootStr), SmallFont, FLinearColor(0.75f, 0.84f, 0.92f));
		Canvas->DrawItem(FootItem);
	}

	// 1b. NET EYLEM VE ÖNERİLEN MADDE / EKİPMAN REHBER BANDI (Üst-Ortada, Uzman mod hariç her zaman açık!)
	if (Manager->GuidanceLevelIndex < 2 && Manager->DispatchCardTimer <= 0.0f)
	{
		const FString ActionStr = Manager->GetCurrentActionInstruction();
		const FString ToolStr = Manager->GetRecommendedToolInstruction();
		const bool bWrongAgentNow = ToolStr.Contains(TEXT("YANLIŞ SEÇİM"));

		const float GW = FMath::Min(760.0f, Canvas->SizeX - 120.0f);
		const float GH = 64.0f;
		const float GX = (Canvas->SizeX - GW) * 0.5f;
		const float GY = 24.0f;

		const FLinearColor AccentCol = bWrongAgentNow ? FLinearColor(1.0f, 0.25f, 0.12f, 1.0f) : FLinearColor(1.0f, 0.82f, 0.15f, 1.0f);
		DrawTacticalPanel(GX, GY, GW, GH, FLinearColor(0.04f, 0.10f, 0.18f, 0.94f), AccentCol);

		FCanvasTextItem ActItem(FVector2D(GX + 16.0f, GY + 10.0f), FText::FromString(TEXT("➜ ") + ActionStr), MedFont ? MedFont : SmallFont, FLinearColor(1.0f, 0.94f, 0.42f));
		Canvas->DrawItem(ActItem);

		FCanvasTextItem ToolItem(FVector2D(GX + 16.0f, GY + 38.0f), FText::FromString(ToolStr), SmallFont,
			bWrongAgentNow ? FLinearColor(1.0f, 0.42f, 0.30f) : FLinearColor(0.45f, 0.95f, 1.0f));
		Canvas->DrawItem(ToolItem);
	}

	// 2. KADEMELİ REHBER (a): TELSİZ KOMUTANI MESAJ BANDI
	if (Manager->CommanderRadioTimer > 0.0f && !Manager->ActiveCommanderRadioText.IsEmpty())
	{
		const float RW = 760.0f;
		const float RH = 44.0f;
		const float RX = (Canvas->SizeX - RW) * 0.5f;
		const float RY = (Manager->HUDWarningTimer > 0.0f) ? 156.0f : 132.0f;
		DrawTacticalPanel(RX, RY, RW, RH, FLinearColor(0.05f, 0.22f, 0.16f, 0.94f), FLinearColor(0.25f, 0.95f, 0.65f, 1.0f));
		FCanvasTextItem CmdItem(FVector2D(RX + 16.0f, RY + 12.0f), FText::FromString(Manager->ActiveCommanderRadioText), SmallFont, FLinearColor(0.85f, 1.0f, 0.90f));
		Canvas->DrawItem(CmdItem);
	}

	// 3. KADEMELİ REHBER (b) & (c): HEDEF VURGU & YÖNLENDİRME OKU
	if (Manager->CurrentHintStage >= 2 && Manager->bHasPriorityTargetLocation)
	{
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		const float DistMeters = PlayerPawn ? (FVector::Dist(PlayerPawn->GetActorLocation(), Manager->ActivePriorityTargetLocation) * 0.01f) : 0.0f;
		const FVector Proj = Canvas->Project(Manager->ActivePriorityTargetLocation);
		const float Pulse = 0.65f + 0.35f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.0f);

		const bool bOnScreen = (Proj.Z > 0.0f && Proj.X > 40.0f && Proj.X < Canvas->SizeX - 40.0f && Proj.Y > 40.0f && Proj.Y < Canvas->SizeY - 40.0f);

		if (bOnScreen)
		{
			// (b) Soluk nabızlı hedef çerçevesi (Stage 2) veya parlak ok (Stage 3)
			const float BoxSize = (Manager->CurrentHintStage >= 3) ? 28.0f : 20.0f;
			const FLinearColor MarkCol = (Manager->CurrentHintStage >= 3)
				? FLinearColor(1.0f, 0.82f, 0.15f, 0.95f * Pulse)
				: FLinearColor(0.30f, 0.90f, 1.0f, 0.62f * Pulse);

			DrawRect(MarkCol, Proj.X - BoxSize * 0.5f, Proj.Y - BoxSize * 0.5f, BoxSize, 2.5f);
			DrawRect(MarkCol, Proj.X - BoxSize * 0.5f, Proj.Y + BoxSize * 0.5f - 2.5f, BoxSize, 2.5f);
			DrawRect(MarkCol, Proj.X - BoxSize * 0.5f, Proj.Y - BoxSize * 0.5f, 2.5f, BoxSize);
			DrawRect(MarkCol, Proj.X + BoxSize * 0.5f - 2.5f, Proj.Y - BoxSize * 0.5f, 2.5f, BoxSize);

			const FString Tag = (Manager->CurrentHintStage >= 3)
				? FString::Printf(TEXT("▼ HEDEF (%.0fm)"), DistMeters)
				: FString::Printf(TEXT("◇ %.0fm"), DistMeters);
			FCanvasTextItem TagItem(FVector2D(Proj.X + BoxSize * 0.6f, Proj.Y - 8.0f), FText::FromString(Tag), SmallFont, MarkCol);
			Canvas->DrawItem(TagItem);
		}
		else if (Manager->CurrentHintStage >= 3)
		{
			// (c) Hedef ekran dışındaysa ekran kenarında yönlendirme oku göster!
			const float CenterX = Canvas->SizeX * 0.5f;
			const float CenterY = Canvas->SizeY * 0.5f;
			FVector2D Dir(Proj.X - CenterX, Proj.Y - CenterY);
			if (Proj.Z <= 0.0f)
			{
				Dir = -Dir;
			}
			Dir.Normalize();

			const float ArrowX = FMath::Clamp(CenterX + Dir.X * (CenterX - 95.0f), 80.0f, Canvas->SizeX - 180.0f);
			const float ArrowY = FMath::Clamp(CenterY + Dir.Y * (CenterY - 95.0f), 90.0f, Canvas->SizeY - 90.0f);

			DrawRect(FLinearColor(0.05f, 0.08f, 0.12f, 0.88f), ArrowX - 10.0f, ArrowY - 12.0f, 150.0f, 28.0f);
			DrawRect(FLinearColor(1.0f, 0.82f, 0.15f, 0.95f), ArrowX - 10.0f, ArrowY - 12.0f, 150.0f, 3.0f);
			FCanvasTextItem ArrowTxt(FVector2D(ArrowX, ArrowY - 6.0f), FText::FromString(FString::Printf(TEXT("➜ HEDEF %.0fm"), DistMeters)), SmallFont, FLinearColor(1.0f, 0.88f, 0.25f));
			Canvas->DrawItem(ArrowTxt);
		}
	}
	// 4. ORMAN SENARYOSU RÜZGÂR GÖSTERGESİ (Yön Oku + Hız km/s + Esinti + Duman Görüş Etkisi)
	for (TActorIterator<AWildfireWindController> WindIt(GetWorld()); WindIt; ++WindIt)
	{
		AWildfireWindController* WindCtrl = *WindIt;
		if (!WindCtrl) continue;

		// Rüzgâr altı yoğun duman görüş düşüşü (ekran duman perdesi)
		if (WindCtrl->DownwindSmokeVisibilityPenalty > 0.08f)
		{
			const float VeilAlpha = FMath::Clamp(WindCtrl->DownwindSmokeVisibilityPenalty * 0.52f, 0.0f, 0.55f);
			DrawRect(FLinearColor(0.14f, 0.13f, 0.12f, VeilAlpha), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
		}

		const float WW = 250.0f;
		const float WH = 104.0f;
		const float WX = Canvas->SizeX - WW - 42.0f;
		const float WY = 162.0f;

		const FLinearColor WindAccent = WindCtrl->bIsGustActive ? FLinearColor(1.0f, 0.45f, 0.12f, 1.0f) : FLinearColor(0.28f, 0.85f, 1.0f, 1.0f);
		DrawTacticalPanel(WX, WY, WW, WH,
			FLinearColor(0.06f, 0.16f, 0.24f, 0.94f),
			WindAccent,
			WindCtrl->bIsGustActive ? TEXT("RUZGAR [SERT ESINTI!]") : TEXT("ORMAN RUZGAR SENSORU"), 24.0f);

		// Pusula yön oku çizimi (Canvas üzerinde 2D yön vektörü)
		const float CX = WX + 42.0f;
		const float CY = WY + 64.0f;
		DrawRect(FLinearColor(0.12f, 0.20f, 0.28f, 0.90f), CX - 24.0f, CY - 24.0f, 48.0f, 48.0f);
		const FVector WDir = WindCtrl->WindDirection.GetSafeNormal2D();
		const FVector2D ArrowStart(CX - WDir.X * 14.0f, CY - WDir.Y * 14.0f);
		const FVector2D ArrowEnd(CX + WDir.X * 16.0f, CY + WDir.Y * 16.0f);
		DrawLine(ArrowStart.X, ArrowStart.Y, ArrowEnd.X, ArrowEnd.Y, WindAccent, 3.0f);
		DrawRect(WindAccent, ArrowEnd.X - 3.5f, ArrowEnd.Y - 3.5f, 7.0f, 7.0f);

		FCanvasTextItem SpdItem(FVector2D(WX + 82.0f, WY + 34.0f),
			FText::FromString(FString::Printf(TEXT("HIZ: %.0f km/s (%s)"), WindCtrl->CurrentWindSpeedKmH, *WindCtrl->GetWindCompassLabel())),
			SmallFont, WindAccent);
		Canvas->DrawItem(SpdItem);

		FCanvasTextItem FbItem(FVector2D(WX + 82.0f, WY + 56.0f),
			FText::FromString(FString::Printf(TEXT("Yangin Hatti: %d hucre"), WindCtrl->WettedFirebreakCellCount)),
			SmallFont, FLinearColor(0.45f, 0.92f, 1.0f));
		Canvas->DrawItem(FbItem);

		const FString SmokeWarn = (WindCtrl->DownwindSmokeVisibilityPenalty > 0.25f)
			? TEXT("DUMAN ALTI! Ruzgar ustune gec")
			: TEXT("Gorus: Acik (Ruzgar ustu)");
		FCanvasTextItem SmkItem(FVector2D(WX + 82.0f, WY + 78.0f), FText::FromString(SmokeWarn), SmallFont,
			(WindCtrl->DownwindSmokeVisibilityPenalty > 0.25f) ? FLinearColor(1.0f, 0.55f, 0.20f) : FLinearColor(0.55f, 0.95f, 0.65f));
		Canvas->DrawItem(SmkItem);
		break;
	}
}

void AFireSimulationHUD::DrawCrosshair()
{
	if (!Canvas) return;

	const float CenterX = Canvas->SizeX * 0.5f;
	const float CenterY = Canvas->SizeY * 0.5f;
	const float CrossSize = 7.0f;
	const FLinearColor CrossColor(1.0f, 1.0f, 1.0f, 0.7f);

	DrawRect(CrossColor, CenterX - CrossSize, CenterY - 1.0f, CrossSize * 2.0f, 2.0f);
	DrawRect(CrossColor, CenterX - 1.0f, CenterY - CrossSize, 2.0f, CrossSize * 2.0f);
}
// DrawScenarioSelectionMenu ve DrawIntroCinematicOverlay -> FireSimulationHUD_Menu.cpp içinde tanımlıdır.
