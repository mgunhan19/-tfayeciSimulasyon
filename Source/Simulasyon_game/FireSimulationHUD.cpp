// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireSimulationHUD.h"
#include "FireClassificationDataAsset.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "FireMissionManager.h"
#include "FirefighterCharacter.h"
#include "FireExtinguisher.h"
#include "FireActor.h"
#include "CivilianVictim.h"
#include "FireAudioHelper.h"
#include "FireTruckVehicle.h"
#include "FireStationPole.h"
#include "BreachDoorActor.h"
#include "ElectricPanelActor.h"
#include "GasValveActor.h"
#include "FireGearLockerActor.h"
#include "EmergencyMedKitActor.h"
#include "FireScenarioManager.h"
#include "FireSimGameInstance.h"
#include "Scenarios/ScenarioDataAsset.h"
#include "Scenarios/ScenarioIntroDirector.h"
#include "Scenarios/WildfireWindController.h"
#include "Scenarios/TrappedVehicleActor.h"
#include "Scenarios/RescueCatActor.h"
#include "FireHintSubsystem.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Engine/Font.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	// Unreal Canvas varsayılan fontunda eksik olan emoji karakterlerini (□□) temizler, Türkçe harfleri (ÇĞİÖŞÜçğıöşü) korur
	FString SanitizeHUDText(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len());
		for (int32 i = 0; i < In.Len(); ++i)
		{
			const TCHAR Ch = In[i];
			const uint32 Code = static_cast<uint32>(Ch);
			if (Code == 0x2013 || Code == 0x2014) { Out.AppendChar(TEXT('-')); continue; }
			if (Code == 0x2022) { Out.AppendChar(TEXT('|')); continue; }
			if (Code == 0x2192 || Code == 0x279C) { Out.Append(TEXT(">>")); continue; }
			if (Code == 0x2713 || Code == 0x2714) { Out.Append(TEXT("[OK]")); continue; }
			if (Code == 0x26A0) { Out.Append(TEXT("[!]")); continue; }
			// Standart ASCII + Latin-1 (ÇÖÜçöü°) + Latin Extended-A (ĞğİıŞş)
			if ((Code >= 0x0020 && Code <= 0x007E) || (Code >= 0x00A0 && Code <= 0x017F))
			{
				Out.AppendChar(Ch);
			}
		}
		Out.TrimStartAndEndInline();
		return Out;
	}
}

AFireSimulationHUD::AFireSimulationHUD()
{
	bShowHUD = true;
	bIsMissionPanelExpanded = false; // Başlangıçta kompakt mod (az yer kaplar)
}

void AFireSimulationHUD::DrawHUD()
{
	// Aktörlerin üstünde uçan durum yazıları (DrawDebugString) gösterilmez
	RemoveAllDebugStrings();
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
		// Unreal ham sol-üst debug yazılarını (AddOnScreenDebugMessage) oyun içi HUD üstüne binmemesi için sustur
		if (GEngine)
		{
			GEngine->bEnableOnScreenDebugMessages = false;
		}

		DrawGameplayHUD(Manager, DrivenTruck);
		DrawHints();
	}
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
	TexSCBAVisor = LoadObject<UTexture2D>(nullptr, TEXT("/Game/FireSimulation/UI/T_SCBA_VisorOverlay.T_SCBA_VisorOverlay"));
	TexVisorCondensation = LoadObject<UTexture2D>(nullptr, TEXT("/Game/FireSimulation/UI/T_Visor_Condensation.T_Visor_Condensation"));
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

void AFireSimulationHUD::DrawSCBAVisorOverlay(AFirefighterCharacter* Firefighter)
{
	if (!Canvas || !Firefighter) return;
	EnsureUITexturesLoaded();

	// 1. İnce SCBA Kask Vizörü Çerçevesi (duman/ısı/termal aktifken daha belirgin)
	const float BaseVisorAlpha = (Firefighter->bIsInSmokeZone || Firefighter->BodyTemperature > 44.0f || Firefighter->bIsThermalVisionActive)
		? 0.42f : 0.18f;
	if (TexSCBAVisor)
	{
		DrawUITexture(TexSCBAVisor, 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY, FLinearColor(1.0f, 1.0f, 1.0f, BaseVisorAlpha));
	}

	// 2. Dinamik Vizör Buğulanması & İs Birikimi: Ekranda leke/siyahlık oluşturmaması için temiz tutuldu
	// 3. Düşük Oksijende Nefes Ritmiyle Daralan Karanlık Kenar Efekti
	if (Firefighter->OxygenPercent < 32.0f)
	{
		const float TimeNow = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		const float Pulse = 0.5f + 0.5f * FMath::Sin(TimeNow * 4.5f);
		const float HypoxiaAlpha = FMath::Clamp((32.0f - Firefighter->OxygenPercent) / 32.0f, 0.0f, 1.0f) * (0.28f + 0.18f * Pulse);
		DrawRect(FLinearColor(0.04f, 0.0f, 0.0f, HypoxiaAlpha), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY * 0.12f);
		DrawRect(FLinearColor(0.04f, 0.0f, 0.0f, HypoxiaAlpha), 0.0f, Canvas->SizeY * 0.88f, Canvas->SizeX, Canvas->SizeY * 0.12f);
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
	const FString TitleStr = TEXT("SES AYARLARI (AUDIO CONTROL)");
	FCanvasTextItem TitleItem(FVector2D(BoxX + 14.0f, BoxY + 10.0f), FText::FromString(TitleStr), MedFont, FLinearColor(0.25f, 0.9f, 1.0f));
	Canvas->DrawItem(TitleItem);

	const FString VolText = bMuted ? TEXT("SES KAPALI (MUTED)") : FString::Printf(TEXT("Seviye: %%%.0f"), MasterVol * 100.0f);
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

	DrawButton(BoxX + 15.0f, BtnY, 90.0f, BtnH, TEXT("[-] KIS"), FLinearColor(0.12f, 0.28f, 0.45f, 0.95f), [&]() {
		UFireAudioHelper::AdjustMasterVolume(-0.1f, GetWorld());
	});

	DrawButton(BoxX + 112.0f, BtnY, 90.0f, BtnH, TEXT("[+] AÇ"), FLinearColor(0.12f, 0.45f, 0.25f, 0.95f), [&]() {
		UFireAudioHelper::AdjustMasterVolume(+0.1f, GetWorld());
	});

	DrawButton(BoxX + 209.0f, BtnY, 101.0f, BtnH, bMuted ? TEXT("AC (M)") : TEXT("MUTE (M)"), bMuted ? FLinearColor(0.48f, 0.15f, 0.15f, 0.95f) : FLinearColor(0.24f, 0.26f, 0.32f, 0.95f), [&]() {
		UFireAudioHelper::ToggleMute(GetWorld());
	});

	// 5. Kısayol Hatırlatması
	const FString HintText = TEXT("Kısayollar: - / + (Kıs / Aç) | M (Sustur)");
	FCanvasTextItem HintItem(FVector2D(BoxX + 15.0f, BoxY + 94.0f), FText::FromString(HintText), SmallFont, FLinearColor(0.65f, 0.75f, 0.85f));
	Canvas->DrawItem(HintItem);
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

		// ESC veya Enter ile ana menüye dönülebilir
		if (PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::Enter))
		{
			if (UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance()))
			{
				GI->ReturnToMainMenu();
			}
			else
			{
				UGameplayStatics::SetGamePaused(GetWorld(), false);
				UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("/Game/FireSimulation/Levels/Lvl_MainMenu")));
			}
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

	// Başlık ve Alt Başlık (112 Olay Sonrası Değerlendirme Raporu — AAR)
	DrawCenteredText(LargeFont, TEXT("112 ITFAIYE OLAY SONRASI DEGERLENDIRME RAPORU (AAR)"), BoxY + 18.0f, FLinearColor(1.0f, 0.95f, 0.25f), 1.05f);
	DrawCenteredText(MedFont, TEXT("Operasyon basariyla tamamlandi - Mudahale, su verimliligi ve guvenlik telemetri ozeti:"), BoxY + 86.0f, FLinearColor(0.9f, 0.98f, 0.95f), 0.96f);

	// İstatistik & AAR Görev Kartı
	DrawRect(FLinearColor(0.04f, 0.09f, 0.14f, 0.92f), BoxX + 35.0f, BoxY + 115.0f, BoxW - 70.0f, 260.0f);
	DrawRect(FLinearColor(0.15f, 0.45f, 0.6f, 0.7f), BoxX + 35.0f, BoxY + 115.0f, BoxW - 70.0f, 2.0f);
	DrawRect(FLinearColor(0.15f, 0.45f, 0.6f, 0.7f), BoxX + 35.0f, BoxY + 375.0f, BoxW - 70.0f, 2.0f);

	const int32 ArrSec = FMath::RoundToInt(Manager->ArrivalTimeSeconds);
	DrawCenteredText(MedFont, FString::Printf(TEXT("Sondurulen Odak: %d / %d  |  Koz Sogutma: %d  |  Yeniden Tutusma: %d"),
		Manager->ExtinguishedFires, Manager->TotalFires, Manager->OverhaulsCompletedCount, Manager->ReignitionEventsCount),
		BoxY + 128.0f, FLinearColor(1.0f, 0.78f, 0.25f), 0.95f);
	DrawCenteredText(MedFont, FString::Printf(TEXT("Kurtarilan Kazazedeler: %d / %d  |  Elektrik: %s  |  Gaz: %s"),
		Manager->RescuedCivilians, Manager->TotalCivilians,
		Manager->bElectricCut ? TEXT("KESILDI") : TEXT("-"),
		Manager->bGasCut ? TEXT("KAPALI") : TEXT("-")),
		BoxY + 162.0f, FLinearColor(0.25f, 0.96f, 0.55f), 0.95f);
	DrawCenteredText(MedFont, FString::Printf(TEXT("Harcanan Su: %.0f L  |  AFFF Kopuk: %.0f L  |  Yapisal Butunluk: %%%.0f"),
		Manager->TotalWaterUsedLiters, Manager->TotalFoamUsedLiters, Manager->StructuralIntegrityPercent),
		BoxY + 196.0f, FLinearColor(0.32f, 0.88f, 1.0f), 0.95f);
	DrawCenteredText(MedFont, FString::Printf(TEXT("Olay Yerine Varis: %02d:%02d  |  Toplam Sure: %02d:%02d (Kalan: %02d:%02d)"),
		ArrSec / 60, ArrSec % 60, Minutes, Seconds, RemSec / 60, RemSec % 60),
		BoxY + 230.0f, FLinearColor(0.40f, 0.96f, 0.55f), 0.95f);
	DrawCenteredText(MedFont, FString::Printf(TEXT("Taktik Havalandirma: %d Cam  |  Yanlis Madde Hatasi: %d  |  BLEVE Patlama: %d"),
		Manager->BrokenWindowsCount, Manager->WrongAgentMistakeCount, Manager->BLEVEExplosionsCount),
		BoxY + 264.0f, (Manager->WrongAgentMistakeCount > 0 || Manager->BLEVEExplosionsCount > 0) ? FLinearColor(1.0f, 0.58f, 0.28f) : FLinearColor(0.75f, 0.95f, 0.88f), 0.95f);

	const FString WaterEffLabel = (Manager->TotalWaterUsedLiters < 650.0f) ? TEXT("MUKEMMEL (Minimum Su Hasari)")
		: ((Manager->TotalWaterUsedLiters < 1400.0f) ? TEXT("IYI (Dengeli Tuketim)") : TEXT("YUKSEK SU TUKETIMI"));
	DrawCenteredText(SmallFont, FString::Printf(TEXT("Su Verimliligi: %s  |  Oncelik Bonusu: +%d  |  Sira Ihlali: %d"),
		*WaterEffLabel, Manager->ProperSequenceBonusEarned, Manager->SequenceViolationCount),
		BoxY + 306.0f, FLinearColor(0.85f, 0.95f, 1.0f), 1.0f);

	const FString WildlifeAndSeqStr = (Manager->TotalForestAnimals > 0)
		? FString::Printf(TEXT("Orman Hayvanlari: %d Kurtarildi / %d Kayip  |  Kullanilan Ipucu: %d"),
			Manager->RescuedForestAnimals, Manager->LostForestAnimals, Manager->HintsUsedCount)
		: FString::Printf(TEXT("Senaryo: %s  |  Zorluk: %s  |  Ipucu: %d"),
			*Manager->GetScenarioDisplayName(), *Manager->GetDifficultyDisplayName(), Manager->HintsUsedCount);
	DrawCenteredText(SmallFont, WildlifeAndSeqStr, BoxY + 338.0f, FLinearColor(0.78f, 0.90f, 0.98f), 1.0f);

	// Kutlama ve Skor Mesajı
	DrawCenteredText(MedFont, FString::Printf(TEXT("TOPLAM SKOR: %d  |  DERECE: %s  |  SENARYO: %s"),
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
	DrawActionButton(BoxX + 90.0f, BtnY, 300.0f, BtnH, TEXT("ANA MENU [ENTER]"), FLinearColor(0.12f, 0.35f, 0.55f, 0.95f), [&]() {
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
	DrawActionButton(BoxX + 410.0f, BtnY, 360.0f, BtnH, TEXT("SIMULASYONDAN CIKIS"), FLinearColor(0.65f, 0.15f, 0.15f, 0.95f), [&]() {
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

		if (PC->WasInputKeyJustPressed(EKeys::Escape))
		{
			if (UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance()))
			{
				GI->ReturnToMainMenu();
			}
			else
			{
				UGameplayStatics::SetGamePaused(GetWorld(), false);
				UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("/Game/FireSimulation/Levels/Lvl_MainMenu")));
			}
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
	DrawDefeatBtn(StartX + BtnW + Gap, BtnY, BtnW, BtnH, TexBtnNavy, TEXT("ANA MENU [ESC]"), FLinearColor(0.12f, 0.30f, 0.55f, 0.95f), [&]() {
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

void AFireSimulationHUD::DrawHints()
{
	if (!Canvas || !GetWorld())
	{
		return;
	}

	UFireHintSubsystem* HintSubsystem = GetWorld()->GetSubsystem<UFireHintSubsystem>();
	if (!HintSubsystem)
	{
		return;
	}

	TArray<FFireHintEntry> ActiveHints;
	HintSubsystem->GetActiveHints(ActiveHints);
	if (ActiveHints.Num() == 0)
	{
		return;
	}

	if (!FSlateApplication::IsInitialized())
	{
		return;
	}

	FSlateRenderer* SlateRenderer = FSlateApplication::Get().GetRenderer();
	if (!SlateRenderer)
	{
		return;
	}

	if (!HintFont)
	{
		HintFont = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	}
	if (!HintFont)
	{
		return;
	}

	const TSharedRef<FSlateFontMeasure> FontMeasure = SlateRenderer->GetFontMeasureService();
	const float S = FMath::Clamp(Canvas->SizeY / 1080.0f, 0.8f, 1.6f);
	const int32 FontSize = FMath::RoundToInt(15.0f * S);
	const FSlateFontInfo FontInfo(HintFont.Get(), FontSize, FName(TEXT("Bold")));

	const float MaxW = FMath::Clamp(Canvas->SizeX - 48.0f, 320.0f, 900.0f * S);
	const float MaxTextW = FMath::Max(120.0f, MaxW - 40.0f * S);
	const float PadX = 20.0f * S;
	const float PadY = 10.0f * S;
	const float LineGap = 4.0f * S;
	const float StripW = 5.0f * S;
	const float BoxGap = 8.0f * S;

	const double Now = GetWorld()->GetTimeSeconds();
	const int32 StartIdx = FMath::Max(0, ActiveHints.Num() - 3);
	float BottomY = Canvas->SizeY * 0.72f;

	for (int32 i = ActiveHints.Num() - 1; i >= StartIdx; --i)
	{
		const FFireHintEntry& Entry = ActiveHints[i];
		FString CleanText = Entry.Text;
		CleanText.ReplaceInline(TEXT("\r\n"), TEXT(" "));
		CleanText.ReplaceInline(TEXT("\n"), TEXT(" "));
		CleanText.ReplaceInline(TEXT("\r"), TEXT(" "));
		CleanText = SanitizeHUDText(CleanText);
		if (CleanText.IsEmpty())
		{
			continue;
		}

		TArray<FString> Words;
		CleanText.ParseIntoArrayWS(Words);
		TArray<FString> Lines;
		if (Words.Num() > 0)
		{
			FString CurrentLine = Words[0];
			for (int32 w = 1; w < Words.Num(); ++w)
			{
				const FString Candidate = CurrentLine + TEXT(" ") + Words[w];
				const FVector2D CandDim = FontMeasure->Measure(Candidate, FontInfo);
				if (CandDim.X <= MaxTextW)
				{
					CurrentLine = Candidate;
				}
				else if (Lines.Num() < 2)
				{
					Lines.Add(CurrentLine);
					CurrentLine = Words[w];
				}
				else
				{
					const FString Ellipsis = TEXT("...");
					if (FontMeasure->Measure(CurrentLine + Ellipsis, FontInfo).X <= MaxTextW)
					{
						CurrentLine += Ellipsis;
					}
					break;
				}
			}
			Lines.Add(CurrentLine);
		}
		if (Lines.Num() == 0)
		{
			continue;
		}

		float WidestLine = 0.0f;
		float LineH = 0.0f;
		for (const FString& Line : Lines)
		{
			const FVector2D Dim = FontMeasure->Measure(Line, FontInfo);
			WidestLine = FMath::Max(WidestLine, static_cast<float>(Dim.X));
			LineH = FMath::Max(LineH, static_cast<float>(Dim.Y));
		}
		if (LineH <= 0.0f)
		{
			LineH = 20.0f * S;
		}

		const float BoxW = FMath::Min(MaxW, WidestLine + 40.0f * S);
		const float BoxH = PadY * 2.0f + Lines.Num() * LineH + FMath::Max(0, Lines.Num() - 1) * LineGap;

		float BoxX = (Canvas->SizeX - BoxW) * 0.5f;
		if (BoxX + BoxW > Canvas->SizeX - 24.0f)
		{
			BoxX = FMath::Max(16.0f, Canvas->SizeX - 24.0f - BoxW);
		}
		const float BoxY = BottomY - BoxH;

		const float Age = static_cast<float>(FMath::Max(0.0, Now - Entry.StartTime));
		const float Alpha = FMath::Clamp(Age / 0.15f, 0.0f, 1.0f);

		DrawRect(FLinearColor(0.012f, 0.020f, 0.042f, 0.80f * Alpha), BoxX, BoxY, BoxW, BoxH);

		FLinearColor StripColor = Entry.Color;
		StripColor.A = Alpha;
		DrawRect(StripColor, BoxX, BoxY, StripW, BoxH);

		const FLinearColor TextColor(0.96f, 0.97f, 1.0f, Alpha);
		float LineY = BoxY + PadY;
		for (const FString& Line : Lines)
		{
			FCanvasTextItem TextItem(FVector2D(BoxX + PadX, LineY), FText::FromString(Line), FontInfo, TextColor);
			Canvas->DrawItem(TextItem);
			LineY += LineH + LineGap;
		}

		BottomY = BoxY - BoxGap;
	}
}
// Oyun içi ekran -> FireSimulationHUD_InGame.cpp
// DrawScenarioSelectionMenu ve DrawIntroCinematicOverlay -> FireSimulationHUD_Menu.cpp içinde tanımlıdır.
