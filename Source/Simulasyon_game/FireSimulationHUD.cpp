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
		DrawMissionEndScreen(Manager, true);
	}
	else if (Manager->MissionStatus == EMissionStatus::Failed)
	{
		DrawMissionEndScreen(Manager, false);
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
