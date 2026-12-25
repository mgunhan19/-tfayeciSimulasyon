// Copyright Epic Games, Inc. All Rights Reserved.
// Oyun içi ekran: görev kartı, mesajlar, yaşam göstergeleri, araç göstergesi, hedef işareti, görev sonu.

#include "FireSimulationHUD.h"
#include "FireMissionManager.h"
#include "TrainingDirector.h"
#include "FireSimGameInstance.h"
#include "Scenarios/ScenarioDataAsset.h"
#include "FirefighterCharacter.h"
#include "FireExtinguisher.h"
#include "FireActor.h"
#include "CivilianVictim.h"
#include "FireTruckVehicle.h"
#include "FireStationPole.h"
#include "BreachDoorActor.h"
#include "ElectricPanelActor.h"
#include "GasValveActor.h"
#include "FireGearLockerActor.h"
#include "Scenarios/WildfireWindController.h"
#include "Scenarios/TrappedVehicleActor.h"
#include "Scenarios/RescueCatActor.h"
#include "Scenarios/ForestAnimalActor.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace FireHudStyle
{
	// Ana menüyle aynı renkler
	static const FLinearColor Panel(0.012f, 0.020f, 0.042f, 0.80f);
	static const FLinearColor Track(0.10f, 0.13f, 0.19f, 0.90f);
	static const FLinearColor Orange(1.0f, 0.30f, 0.05f, 1.0f);
	static const FLinearColor Yellow(1.0f, 0.68f, 0.10f, 1.0f);
	static const FLinearColor Red(0.90f, 0.06f, 0.04f, 1.0f);
	static const FLinearColor Green(0.16f, 0.75f, 0.32f, 1.0f);
	static const FLinearColor Blue(0.12f, 0.52f, 0.95f, 1.0f);
	static const FLinearColor White(0.94f, 0.96f, 1.0f, 1.0f);
	static const FLinearColor Dim(0.46f, 0.53f, 0.64f, 1.0f);

	static bool IsKeyToken(const FString& Token)
	{
		static const TSet<FString> Keys = {
			TEXT("E"), TEXT("V"), TEXT("R"), TEXT("F"), TEXT("K"), TEXT("H"), TEXT("T"), TEXT("Q"), TEXT("J"), TEXT("N"), TEXT("M"),
			TEXT("P"), TEXT("U"), TEXT("C"), TEXT("X"), TEXT("W"), TEXT("A"), TEXT("S"), TEXT("D"), TEXT("SOL TIK"), TEXT("1"), TEXT("2"), TEXT("3"),
			TEXT("W/S"), TEXT("S/F"), TEXT("TAB"), TEXT("ESC") };
		return Keys.Contains(Token);
	}

	// Yazı tipinde olmayan emojileri atar, Türkçe harfleri korur
	static FString Clean(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len());
		for (int32 i = 0; i < In.Len(); ++i)
		{
			const uint32 Code = static_cast<uint32>(In[i]);
			if (Code == 0x2013 || Code == 0x2014) { Out.AppendChar(TEXT('-')); continue; }
			if (Code == 0x2192 || Code == 0x279C) { Out.AppendChar(TEXT('>')); continue; }
			if (Code == 0x000A || Code == 0x000D) { Out.AppendChar(TEXT(' ')); continue; }
			if ((Code >= 0x0020 && Code <= 0x007E) || (Code >= 0x00A0 && Code <= 0x017F))
			{
				Out.AppendChar(In[i]);
			}
		}
		Out.ReplaceInline(TEXT("[!]"), TEXT(""));
		Out.ReplaceInline(TEXT("[OK]"), TEXT(""));
		Out.ReplaceInline(TEXT("[TELSİZ]"), TEXT(""));
		Out.TrimStartAndEndInline();
		return Out;
	}
}

// ----------------- ÇİZİM YARDIMCILARI -----------------

float AFireSimulationHUD::HudScale() const
{
	return Canvas ? FMath::Clamp(Canvas->SizeY / 1080.0f, 0.62f, 2.0f) : 1.0f;
}

bool AFireSimulationHUD::EnsureHudFont()
{
	if (!HintFont)
	{
		HintFont = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	}
	return HintFont != nullptr && FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer() != nullptr;
}

FVector2D AFireSimulationHUD::HudMeasure(const FString& Str, float Size, bool bBold) const
{
	const FSlateFontInfo Info(HintFont.Get(), FMath::Max(7, FMath::RoundToInt(Size * HudScale())), FName(bBold ? TEXT("Bold") : TEXT("Regular")));
	const FVector2D Dim = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Str, Info);
	return Dim;
}

void AFireSimulationHUD::HudText(float X, float Y, const FString& Str, float Size, const FLinearColor& Color, bool bBold)
{
	if (Str.IsEmpty()) return;
	const FSlateFontInfo Info(HintFont.Get(), FMath::Max(7, FMath::RoundToInt(Size * HudScale())), FName(bBold ? TEXT("Bold") : TEXT("Regular")));
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Str), Info, Color);
	Canvas->DrawItem(Item);
}

/** [E] gibi tuşları sarı kutu içinde çizer. bDraw kapalıysa yalnızca genişliği ölçer. */
float AFireSimulationHUD::HudRichText(float X, float Y, const FString& Str, float Size, const FLinearColor& Color, bool bBold, bool bDraw)
{
	const float S = HudScale();
	const float LineH = HudMeasure(TEXT("Ag"), Size, bBold).Y;
	float CurX = X;
	int32 Pos = 0;

	auto Plain = [&](const FString& Part)
	{
		if (Part.IsEmpty()) return;
		if (bDraw) HudText(CurX, Y, Part, Size, Color, bBold);
		CurX += HudMeasure(Part, Size, bBold).X;
	};

	while (Pos < Str.Len())
	{
		const int32 Open = Str.Find(TEXT("["), ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos);
		const int32 Close = (Open != INDEX_NONE) ? Str.Find(TEXT("]"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open) : INDEX_NONE;
		if (Open == INDEX_NONE || Close == INDEX_NONE)
		{
			Plain(Str.Mid(Pos));
			break;
		}
		const FString Token = Str.Mid(Open + 1, Close - Open - 1);
		if (!FireHudStyle::IsKeyToken(Token))
		{
			Plain(Str.Mid(Pos, Close - Pos + 1));
			Pos = Close + 1;
			continue;
		}
		Plain(Str.Mid(Pos, Open - Pos));
		const FVector2D KeyDim = HudMeasure(Token, Size * 0.92f, true);
		const float KeyW = FMath::Max(static_cast<float>(KeyDim.X) + 12.0f * S, LineH);
		if (bDraw)
		{
			DrawRect(FireHudStyle::Yellow, CurX, Y - 1.0f * S, KeyW, LineH + 2.0f * S);
			HudText(CurX + (KeyW - KeyDim.X) * 0.5f, Y + (LineH - KeyDim.Y) * 0.5f, Token, Size * 0.92f, FLinearColor(0.02f, 0.02f, 0.03f, 1.0f), true);
		}
		CurX += KeyW + 2.0f * S;
		Pos = Close + 1;
	}
	return CurX - X;
}

void AFireSimulationHUD::HudPanel(float X, float Y, float W, float H, const FLinearColor& Accent)
{
	DrawRect(FireHudStyle::Panel, X, Y, W, H);
	DrawRect(Accent, X, Y, FMath::Max(2.0f, 4.0f * HudScale()), H);
}

void AFireSimulationHUD::HudBar(float X, float Y, float W, float H, float Ratio, const FLinearColor& Fill)
{
	DrawRect(FireHudStyle::Track, X, Y, W, H);
	DrawRect(Fill, X, Y, W * FMath::Clamp(Ratio, 0.0f, 1.0f), H);
}

void AFireSimulationHUD::HudWrap(const FString& Str, float Size, bool bBold, float MaxW, int32 MaxLines, TArray<FString>& OutLines)
{
	OutLines.Reset();
	TArray<FString> Words;
	Str.ParseIntoArrayWS(Words);
	FString Line;
	for (const FString& Word : Words)
	{
		const FString Candidate = Line.IsEmpty() ? Word : (Line + TEXT(" ") + Word);
		if (Line.IsEmpty() || HudRichText(0.0f, 0.0f, Candidate, Size, FireHudStyle::White, bBold, false) <= MaxW)
		{
			Line = Candidate;
			continue;
		}
		if (OutLines.Num() + 1 >= MaxLines)
		{
			Line += TEXT("...");
			break;
		}
		OutLines.Add(Line);
		Line = Word;
	}
	if (!Line.IsEmpty()) OutLines.Add(Line);
}

/** Ortalanmış mesaj kutusu. Y, bir sonraki kutunun başlangıcına ilerler; kutular üst üste binmez. */
void AFireSimulationHUD::HudMessage(float& Y, const FString& Title, const FString& Body, const FString& Sub, const FLinearColor& Accent, float BodySize)
{
	const float S = HudScale();
	const float PadX = 18.0f * S;
	const float PadY = 10.0f * S;
	const float MaxTextW = FMath::Max(200.0f, FMath::Min(720.0f * S, Canvas->SizeX - 860.0f * S));

	TArray<FString> Lines;
	HudWrap(Body, BodySize, true, MaxTextW, 3, Lines);
	TArray<FString> SubLines;
	if (!Sub.IsEmpty()) HudWrap(Sub, 13.0f, false, MaxTextW, 2, SubLines);

	const float TitleH = Title.IsEmpty() ? 0.0f : (HudMeasure(TEXT("Ag"), 12.0f, true).Y + 3.0f * S);
	const float LineH = HudMeasure(TEXT("Ag"), BodySize, true).Y + 3.0f * S;
	const float SubH = HudMeasure(TEXT("Ag"), 13.0f, false).Y + 3.0f * S;

	float TextW = Title.IsEmpty() ? 0.0f : HudMeasure(Title, 12.0f, true).X;
	for (const FString& L : Lines) TextW = FMath::Max(TextW, HudRichText(0, 0, L, BodySize, FireHudStyle::White, true, false));
	for (const FString& L : SubLines) TextW = FMath::Max(TextW, HudRichText(0, 0, L, 13.0f, FireHudStyle::White, false, false));

	const float W = TextW + PadX * 2.0f;
	const float H = PadY * 2.0f + TitleH + Lines.Num() * LineH + SubLines.Num() * SubH;
	const float X = (Canvas->SizeX - W) * 0.5f;
	HudPanel(X, Y, W, H, Accent);

	float TY = Y + PadY;
	if (!Title.IsEmpty())
	{
		HudText(X + PadX, TY, Title, 12.0f, Accent, true);
		TY += TitleH;
	}
	for (const FString& L : Lines)
	{
		HudRichText(X + PadX, TY, L, BodySize, FireHudStyle::White, true, true);
		TY += LineH;
	}
	for (const FString& L : SubLines)
	{
		HudRichText(X + PadX, TY, L, 13.0f, FireHudStyle::Dim, false, true);
		TY += SubH;
	}
	Y += H + 8.0f * S;
}

void AFireSimulationHUD::HudProgress(const FString& Title, const FString& Sub, float Ratio, const FLinearColor& Accent)
{
	const float S = HudScale();
	const float W = 520.0f * S;
	const float H = 82.0f * S;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = Canvas->SizeY * 0.78f;
	HudPanel(X, Y, W, H, Accent);
	HudRichText(X + 18.0f * S, Y + 10.0f * S, Title, 16.0f, FireHudStyle::White, true, true);
	HudBar(X + 18.0f * S, Y + 40.0f * S, W - 36.0f * S, 8.0f * S, Ratio, Accent);
	HudRichText(X + 18.0f * S, Y + 55.0f * S, Sub, 13.0f, FireHudStyle::Dim, false, true);
}

// ----------------- ANA AKIŞ -----------------

void AFireSimulationHUD::DrawGameplayHUD(AFireMissionManager* Manager, AFireTruckVehicle* Truck)
{
	if (!Canvas || !Manager || !GetWorld() || !EnsureHudFont()) return;

	const float S = HudScale();
	AFirefighterCharacter* Firefighter = Cast<AFirefighterCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));

	if (Firefighter && !Truck && Firefighter->SteamVeilIntensity > 0.02f)
	{
		const float SteamAlpha = FMath::Clamp(Firefighter->SteamVeilIntensity * 0.42f, 0.0f, 0.42f);
		DrawRect(FLinearColor(0.92f, 0.95f, 0.98f, SteamAlpha), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
	}

	if (Firefighter && Firefighter->bIsSleepingInBed && Manager->TrainingDirector)
	{
		DrawTrainingCard(Manager, Firefighter);
		return;
	}

	if (Firefighter && Firefighter->bIsSleepingInBed)
	{
		float BedY = Canvas->SizeY * 0.40f;
		if (Manager->bIsDispatchActive)
		{
			HudMessage(BedY, TEXT("ACİL İHBAR"), TEXT("[T] Yataktan kalk"), TEXT(""), FireHudStyle::Red, 24.0f);
		}
		else
		{
			HudMessage(BedY, TEXT("NÖBET ODASI"), TEXT("İhbar bekleniyor"), TEXT("[T] Hemen kalk"), FireHudStyle::Yellow, 20.0f);
		}
		return;
	}

	DrawWindIndicator();
	if (Firefighter && !Truck)
	{
		DrawSCBAVisorOverlay(Firefighter);
		if (Firefighter->bIsThermalVisionActive) DrawThermalOverlay(Firefighter);
	}

	DrawObjectiveMarker(Manager);
	if (Manager->TrainingDirector)
	{
		DrawTrainingCard(Manager, Truck ? nullptr : Firefighter);
	}
	else
	{
		DrawTaskCard(Manager);
		DrawScorePopup(Manager);
		DrawTopMessages(Manager, Truck ? nullptr : Firefighter);
	}

	if (Truck)
	{
		DrawDrivingOverlay(Truck);
		return;
	}
	if (!Firefighter) return;

	DrawFirefighterVitals(Firefighter);
	DrawCrosshair();

	// Alt orta: ilerleme çubuğu varsa o, yoksa yakındaki işin tuşu
	for (TActorIterator<AFireGearLockerActor> LockerIt(GetWorld()); LockerIt; ++LockerIt)
	{
		if (LockerIt->bIsDressing)
		{
			HudProgress(FireHudStyle::Clean(LockerIt->CurrentDressingStepLabel), TEXT("Teçhizat giyiliyor"),
				LockerIt->DressingProgressPercent / 100.0f, FireHudStyle::Orange);
			return;
		}
	}
	if (ABreachDoorActor* Door = Manager->EntryBreachDoor)
	{
		if (!Door->bIsBreached && Door->bIsPlayerNearby)
		{
			const FString Title = Door->bIsPlayerForcing
				? FString::Printf(TEXT("Kapı zorlanıyor  %%%.0f"), Door->BreachProgressPercent)
				: (Door->bTriedOpeningOnce ? FString(TEXT("Kapı kilitli: [E] basılı tut")) : FString(TEXT("[E] Kapıyı aç")));
			HudProgress(Title, Door->bHeatCheckPerformed ? TEXT("[2] Balta ile kır") : TEXT("[T] Önce kapının ısısını kontrol et   [2] Balta ile kır"),
				Door->BreachProgressPercent / 100.0f, FireHudStyle::Orange);
			return;
		}
	}

	FString Prompt = GetNearbyInteractionText(Manager, Firefighter);
	if (Prompt.IsEmpty() && Firefighter->bIsLookingAtClosedDoor)
	{
		Prompt = TEXT("[T] Kapının ısısını kontrol et   [2] Balta ile kır");
	}
	float PromptY = Canvas->SizeY * 0.80f;
	if (!Prompt.IsEmpty())
	{
		HudMessage(PromptY, TEXT(""), Prompt, TEXT(""), FireHudStyle::Yellow, 17.0f);
	}
	if (Firefighter->DoorHeatCheckTimer > 0.0f && !Firefighter->DoorHeatCheckMessage.IsEmpty())
	{
		HudMessage(PromptY, TEXT("KAPI ISISI"), FireHudStyle::Clean(Firefighter->DoorHeatCheckMessage), TEXT(""), Firefighter->DoorHeatCheckColor, 14.0f);
	}

	// Tuş hatırlatması yalnızca tam rehberde
	if (Manager->GuidanceLevelIndex == 0)
	{
		const FString Keys = Firefighter->bHasTruckHose
			? TEXT("[R] Vana   [Q] Madde   [X] Jet / sis   [2] Balta   [3] Termal")
			: TEXT("[R] Hortum   [2] Balta   [3] Termal   [F] Fener");
		const float KW = HudRichText(0, 0, Keys, 13.0f, FireHudStyle::Dim, false, false);
		HudRichText(Canvas->SizeX - KW - 24.0f * S, Canvas->SizeY - 40.0f * S, Keys, 13.0f, FireHudStyle::White, false, true);
	}
}

void AFireSimulationHUD::DrawTrainingCard(AFireMissionManager* Manager, AFirefighterCharacter* Firefighter)
{
	const ATrainingDirector* Training = Manager->TrainingDirector;
	if (!Training) return;

	const float S = HudScale();
	const float W = FMath::Min(860.0f * S, Canvas->SizeX - 48.0f * S);
	const float Pad = 22.0f * S;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = 24.0f * S;

	TArray<FString> Task;
	TArray<FString> Why;
	HudWrap(Training->GetInstruction(), 21.0f, true, W - Pad * 2.0f, 2, Task);
	HudWrap(Training->GetExplanation(), 15.0f, false, W - Pad * 2.0f, 2, Why);
	const float TaskH = HudMeasure(TEXT("Ag"), 21.0f, true).Y + 5.0f * S;
	const float WhyH = HudMeasure(TEXT("Ag"), 15.0f, false).Y + 3.0f * S;
	const float HeadH = 34.0f * S;
	const float H = 14.0f * S + HeadH + Task.Num() * TaskH + 4.0f * S + Why.Num() * WhyH + 14.0f * S;
	HudPanel(X, Y, W, H, FireHudStyle::Yellow);

	const int32 Count = ATrainingDirector::GetStepCount();
	const int32 Done = Training->IsFinished() ? Count : Training->GetStepNumber() - 1;
	const FString Counter = FString::Printf(TEXT("%d / %d"), Training->GetStepNumber(), Count);
	HudText(X + Pad, Y + 11.0f * S, TEXT("EĞİTİM"), 13.0f, FireHudStyle::Yellow, true);
	HudText(X + W - Pad - HudMeasure(Counter, 13.0f, true).X, Y + 11.0f * S, Counter, 13.0f, FireHudStyle::White, true);

	// Her adım için bir parça
	const float Gap = 3.0f * S;
	const float PartW = (W - Pad * 2.0f - Gap * (Count - 1)) / Count;
	for (int32 i = 0; i < Count; ++i)
	{
		const FLinearColor Color = i < Done ? FireHudStyle::Green : (i == Done ? FireHudStyle::Yellow : FireHudStyle::Track);
		DrawRect(Color, X + Pad + i * (PartW + Gap), Y + 33.0f * S, PartW, 5.0f * S);
	}

	float TY = Y + 14.0f * S + HeadH;
	for (const FString& Line : Task)
	{
		HudRichText(X + Pad, TY, Line, 21.0f, FireHudStyle::White, true, true);
		TY += TaskH;
	}
	TY += 4.0f * S;
	for (const FString& Line : Why)
	{
		HudRichText(X + Pad, TY, Line, 15.0f, FLinearColor(0.72f, 0.78f, 0.88f, 1.0f), false, true);
		TY += WhyH;
	}

	float WarnY = Y + H + 8.0f * S;
	if (Manager->HUDWarningTimer > 0.0f && !Manager->HUDWarningMessage.IsEmpty())
	{
		HudMessage(WarnY, TEXT("DİKKAT"), FireHudStyle::Clean(Manager->HUDWarningMessage), TEXT(""), FireHudStyle::Red, 15.0f);
	}
}

void AFireSimulationHUD::DrawTaskCard(AFireMissionManager* Manager)
{
	const float S = HudScale();
	const float X = 24.0f * S;
	const float Y = 24.0f * S;
	float W = 390.0f * S;
	const float RowH = 25.0f * S;
	const bool bAll = bIsMissionPanelExpanded;

	struct FRow { FString Title; bool bDone; bool bActive; };
	TArray<FRow> Rows;
	int32 DoneCount = 0;
	const int32 StepCount = Manager->GetPriorityStepCount();
	for (int32 i = 0; i < StepCount; ++i)
	{
		FString Title, Loc;
		bool bDone = false, bActive = false, bViolated = false;
		if (!Manager->GetPriorityStepInfo(i, Title, Loc, bDone, bActive, bViolated)) continue;
		if (bDone) ++DoneCount;
		// Kapalıyken yalnızca sıradaki iki görev görünür
		if (bAll || (!bDone && Rows.Num() < 2)) Rows.Add({ FireHudStyle::Clean(Title), bDone, bActive });
	}
	// Kutu en uzun görev adına göre genişler, yazı dışarı taşmaz
	for (const FRow& Row : Rows)
	{
		W = FMath::Max(W, HudMeasure(Row.Title, 14.0f, Row.bActive).X + 58.0f * S);
	}
	W = FMath::Min(W, 470.0f * S);

	struct FExtra { FString Key; FString Value; };
	TArray<FExtra> Extra;
	auto AddExtra = [&Extra](const FString& Key, const FString& Value) { FExtra Item; Item.Key = Key; Item.Value = Value; Extra.Add(Item); };
	if (bAll)
	{
		AddExtra(TEXT("Puan"), FString::FromInt(Manager->TotalScore));
		if (Manager->ElectricPanelActor) AddExtra(TEXT("Elektrik"), Manager->bElectricCut ? TEXT("Kesildi") : TEXT("Açık"));
		if (Manager->GasValveActor) AddExtra(TEXT("Doğalgaz"), Manager->bGasCut ? TEXT("Kesildi") : TEXT("Açık"));
		if (Manager->TotalForestAnimals > 0) AddExtra(TEXT("Hayvanlar"), FString::Printf(TEXT("%d / %d"), Manager->RescuedForestAnimals, Manager->TotalForestAnimals));
	}

	const float HeadH = 48.0f * S;
	const float FootH = 28.0f * S;
	const float H = HeadH + (Rows.Num() + Extra.Num()) * RowH + (Extra.Num() > 0 ? 10.0f * S : 0.0f) + FootH;
	HudPanel(X, Y, W, H, FireHudStyle::Orange);
	TaskCardBottom = Y + H;

	// Başlık: kalan süre ve sayılar
	const int32 Remaining = FMath::Max(0, FMath::RoundToInt(Manager->MaxMissionTime - Manager->ElapsedTime));
	HudText(X + 18.0f * S, Y + 8.0f * S, FString::Printf(TEXT("%02d:%02d"), Remaining / 60, Remaining % 60), 22.0f,
		Remaining <= 60 ? FireHudStyle::Red : FireHudStyle::White, true);

	FString Counts;
	if (Manager->TotalFires > 0) Counts += FString::Printf(TEXT("Yangın %d/%d"), Manager->ExtinguishedFires, Manager->TotalFires);
	if (Manager->TotalCivilians > 0) Counts += FString::Printf(TEXT("%sSivil %d/%d"), Counts.IsEmpty() ? TEXT("") : TEXT("    "), Manager->RescuedCivilians, Manager->TotalCivilians);
	HudText(X + W - 16.0f * S - HudMeasure(Counts, 14.0f, true).X, Y + 15.0f * S, Counts, 14.0f, FireHudStyle::Yellow, true);

	float RY = Y + HeadH;
	for (const FRow& Row : Rows)
	{
		if (Row.bActive) DrawRect(FLinearColor(1.0f, 0.30f, 0.05f, 0.16f), X + 4.0f * S, RY - 2.0f * S, W - 4.0f * S, RowH);
		const float Box = 11.0f * S;
		const FLinearColor BoxCol = Row.bDone ? FireHudStyle::Green : (Row.bActive ? FireHudStyle::Orange : FireHudStyle::Dim);
		DrawRect(BoxCol, X + 18.0f * S, RY + 4.0f * S, Box, Box);
		if (!Row.bDone) DrawRect(FLinearColor(0.012f, 0.020f, 0.042f, 1.0f), X + 20.0f * S, RY + 6.0f * S, Box - 4.0f * S, Box - 4.0f * S);

		float Size = 14.0f;
		const float MaxTitleW = W - 56.0f * S;
		const float TitleW = HudMeasure(Row.Title, Size, Row.bActive).X;
		if (TitleW > MaxTitleW) Size *= MaxTitleW / TitleW;
		HudText(X + 40.0f * S, RY, Row.Title, Size, Row.bActive ? FireHudStyle::White : FireHudStyle::Dim, Row.bActive);
		RY += RowH;
	}
	if (Extra.Num() > 0)
	{
		DrawRect(FireHudStyle::Track, X + 18.0f * S, RY + 3.0f * S, W - 34.0f * S, 1.0f);
		RY += 10.0f * S;
		for (const FExtra& E : Extra)
		{
			HudText(X + 18.0f * S, RY, E.Key, 14.0f, FireHudStyle::Dim, false);
			HudText(X + W - 16.0f * S - HudMeasure(E.Value, 14.0f, true).X, RY, E.Value, 14.0f, FireHudStyle::White, true);
			RY += RowH;
		}
	}

	const FString Foot = bAll
		? TEXT("[TAB] Kapat   [J] Rehber düzeyi")
		: FString::Printf(TEXT("[TAB] Bütün görevler (%d/%d)"), DoneCount, StepCount);
	HudRichText(X + 18.0f * S, RY + 5.0f * S, Foot, 12.0f, FireHudStyle::Dim, false, true);
}

void AFireSimulationHUD::HudStar(float X, float Y, float Size, bool bEarned)
{
	if (!TexStar)
	{
		TexStar = LoadObject<UTexture2D>(nullptr, TEXT("/Game/FireSimulation/UI/T_Yildiz.T_Yildiz"));
	}
	DrawUITexture(TexStar, X, Y, Size, Size, bEarned ? FireHudStyle::Yellow : FireHudStyle::Track);
}

void AFireSimulationHUD::DrawScorePopup(AFireMissionManager* Manager)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (LastShownScore < 0)
	{
		LastShownScore = Manager->TotalScore;
	}
	if (Manager->TotalScore != LastShownScore)
	{
		// Art arda gelen puanlar tek yazıda toplanır
		const int32 Change = Manager->TotalScore - LastShownScore;
		PopupAmount = Now - PopupStart < 1.0f ? PopupAmount + Change : Change;
		PopupStart = Now;
		LastShownScore = Manager->TotalScore;
	}

	constexpr float Seconds = 1.8f;
	const float Age = Now - PopupStart;
	if (Age >= Seconds || PopupAmount == 0) return;

	const float S = HudScale();
	FLinearColor Color = PopupAmount > 0 ? FireHudStyle::Yellow : FireHudStyle::Red;
	Color.A = FMath::Clamp((Seconds - Age) / 0.5f, 0.0f, 1.0f);
	const float Slide = 14.0f * S * FMath::Square(1.0f - FMath::Clamp(Age / 0.2f, 0.0f, 1.0f));
	HudText(42.0f * S, TaskCardBottom + 8.0f * S + Slide, FString::Printf(TEXT("%+d"), PopupAmount), 24.0f, Color, true);
}

void AFireSimulationHUD::DrawTopMessages(AFireMissionManager* Manager, AFirefighterCharacter* Firefighter)
{
	const float S = HudScale();
	float Y = 24.0f * S;

	if (Manager->DispatchCardTimer > 0.0f && !Manager->ActiveDispatchMessage.IsEmpty())
	{
		HudMessage(Y, TEXT("MERKEZ İHBARI"), FireHudStyle::Clean(Manager->ActiveDispatchMessage),
			FireHudStyle::Clean(Manager->ActiveIncidentClassDescription), FireHudStyle::Red, 15.0f);
	}
	else if (Manager->GuidanceLevelIndex < 2)
	{
		FString Tool;
		FLinearColor Accent = FireHudStyle::Orange;
		if (Firefighter && Manager->bArrivedAtScene)
		{
			Tool = Manager->GetRecommendedToolInstruction();
			if (Tool.Contains(TEXT("YANLIŞ SEÇİM"))) Accent = FireHudStyle::Red;
			Tool = FireHudStyle::Clean(Tool);
		}
		HudMessage(Y, TEXT(""), FireHudStyle::Clean(Manager->GetCurrentActionInstruction()), Tool, Accent, 16.0f);
	}

	if (Firefighter && Firefighter->bIsPASSAlarmActive)
	{
		const float Pulse = 0.60f + 0.40f * FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * 5.0f));
		HudMessage(Y, TEXT("PASS ALARMI"), FireHudStyle::Clean(Firefighter->PASSAlarmReason), TEXT(""),
			FLinearColor(0.95f * Pulse, 0.06f, 0.04f, 1.0f), 16.0f);
	}
	if (Manager->HUDWarningTimer > 0.0f && !Manager->HUDWarningMessage.IsEmpty())
	{
		HudMessage(Y, TEXT("DİKKAT"), FireHudStyle::Clean(Manager->HUDWarningMessage), TEXT(""), FireHudStyle::Red, 15.0f);
	}
	else if (Manager->CommanderRadioTimer > 0.0f && !Manager->ActiveCommanderRadioText.IsEmpty())
	{
		HudMessage(Y, TEXT("TELSİZ"), FireHudStyle::Clean(Manager->ActiveCommanderRadioText), TEXT(""), FireHudStyle::Blue, 14.0f);
	}
	else if (Firefighter && Firefighter->RadioMessageTimer > 0.0f && !Firefighter->LastRadioMessage.IsEmpty())
	{
		HudMessage(Y, TEXT("TELSİZ"), FireHudStyle::Clean(Firefighter->LastRadioMessage), TEXT(""), FireHudStyle::Blue, 14.0f);
	}
}

FString AFireSimulationHUD::GetNearbyInteractionText(AFireMissionManager* Manager, AFirefighterCharacter* Firefighter) const
{
	FString NearbyInteractionText = TEXT("");
	if (Firefighter && !Firefighter->bIsSleepingInBed)
	{
		const FVector FPos = Firefighter->GetActorLocation();

		// İstasyon Teçhizat Dolabı (Kıyafet + Kask + SCBA)
		for (TActorIterator<AFireGearLockerActor> LockerIt(GetWorld()); LockerIt; ++LockerIt)
		{
			if (!LockerIt->bGearTaken && !LockerIt->bIsDressing && LockerIt->bIsPlayerNearby)
			{
				NearbyInteractionText = TEXT("[E] Kıyafet, kask ve tüpü giy");
				break;
			}
		}

		// İtfaiye Kayma Borusu
		if (NearbyInteractionText.IsEmpty())
		{
			for (TActorIterator<AFireStationPole> PoleIt(GetWorld()); PoleIt; ++PoleIt)
			{
				if (PoleIt->bIsSliding)
				{
					return TEXT("");
				}
				if (FVector::Dist2D(FPos, PoleIt->GetActorLocation()) < 350.0f && FPos.Z > 200.0f)
				{
					NearbyInteractionText = Firefighter->bHasEquippedTurnoutGear
						? TEXT("[F] Direkten garaja in")
						: TEXT("Önce kırmızı dolaptan kıyafet ve kask giyin");
					break;
				}
			}
		}

		// İtfaiye Aracı (Kilitli apartman kapısının hemen önündeyken kamyona bin ipucu üst üste binmesin)
		const bool bNearLockedDoor = (Manager->EntryBreachDoor && !Manager->EntryBreachDoor->bIsBreached && Manager->EntryBreachDoor->bIsPlayerNearby);
		bool bNearPriorityInteractable = false;
		if (NearbyInteractionText.IsEmpty() && !bNearLockedDoor)
		{
			for (TActorIterator<ATrappedVehicleActor> TrappedIt(GetWorld()); TrappedIt; ++TrappedIt)
			{
				if (!TrappedIt->bDoorCutOpen && FVector::Dist2D(FPos, TrappedIt->GetActorLocation()) < 340.0f)
				{
					bNearPriorityInteractable = true;
					break;
				}
			}
			if (!bNearPriorityInteractable)
			{
				for (TActorIterator<ARescueCatActor> CatIt(GetWorld()); CatIt; ++CatIt)
				{
					if ((CatIt->CatState == ECatRescueState::ScaredOnBranch || CatIt->CatState == ECatRescueState::CalmedReady) &&
						FVector::Dist(FPos, CatIt->GetActorLocation()) < 320.0f)
					{
						bNearPriorityInteractable = true;
						break;
					}
				}
			}
		}
		// [E] öncelik sırası FirefighterCharacter::InteractWithNearbyExtinguisher ile aynıdır
		if (Firefighter->AssistedVictim)
		{
			NearbyInteractionText = TEXT("[E] Kazazedeyi yere bırak");
		}
		else if (NearbyInteractionText.IsEmpty() && !bNearLockedDoor && !bNearPriorityInteractable)
		{
			const float InteractRange = 250.0f;
			for (TActorIterator<AElectricPanelActor> PanelIt(GetWorld()); PanelIt; ++PanelIt)
			{
				if (!PanelIt->bIsPowerCut && FVector::Dist(FPos, PanelIt->GetActorLocation()) < InteractRange)
				{
					NearbyInteractionText = TEXT("[E] Ana elektrik şalterini kapat");
					break;
				}
			}
			if (NearbyInteractionText.IsEmpty())
			{
				for (TActorIterator<AGasValveActor> ValveIt(GetWorld()); ValveIt; ++ValveIt)
				{
					if (!ValveIt->bIsGasCut && FVector::Dist(FPos, ValveIt->GetActorLocation()) < InteractRange)
					{
						NearbyInteractionText = TEXT("[E] Doğalgaz vanasını kapat");
						break;
					}
				}
			}
			if (NearbyInteractionText.IsEmpty())
			{
				for (TActorIterator<ACivilianVictim> VictimIt(GetWorld()); VictimIt; ++VictimIt)
				{
					if (!VictimIt->bIsRescued && !VictimIt->bIsBeingAssisted && FVector::Dist(FPos, VictimIt->GetActorLocation()) < InteractRange)
					{
						NearbyInteractionText = FString::Printf(TEXT("[E] Kazazedeyi taşı (%s)"), *VictimIt->GetTriageLabel());
						break;
					}
				}
			}
		}
		// Eğitimde araca binme adımı geçince bu yazı çıkmaz
		const bool bTruckPromptAllowed = !Firefighter->GetPoseAnim() && (!Manager->TrainingDirector || Manager->TrainingDirector->IsTruckStep());
		if (NearbyInteractionText.IsEmpty() && !bNearLockedDoor && !bNearPriorityInteractable && bTruckPromptAllowed)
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
					NearbyInteractionText = Firefighter->bHasEquippedTurnoutGear
						? TEXT("[V] İtfaiye aracına bin")
						: TEXT("Önce kırmızı dolaptan kıyafet ve kask giyin");
					break;
				}
			}
		}
	}
	// Orman hayvanı yakındaysa yönlendirme tuşu
	if (NearbyInteractionText.IsEmpty() && Firefighter)
	{
		for (TActorIterator<AForestAnimalActor> AnimalIt(GetWorld()); AnimalIt; ++AnimalIt)
		{
			if (AnimalIt->AIState != EForestAnimalAIState::Dead && AnimalIt->AIState != EForestAnimalAIState::Rescued &&
				AnimalIt->AIState != EForestAnimalAIState::GuidedToSafety &&
				FVector::Dist2D(Firefighter->GetActorLocation(), AnimalIt->GetActorLocation()) < 900.0f)
			{
				NearbyInteractionText = AnimalIt->bIsOnFire ? TEXT("Yanan hayvana su sık") : TEXT("[H] Hayvanları güvenli alana yönlendir");
				break;
			}
		}
	}
	return NearbyInteractionText;
}

void AFireSimulationHUD::DrawFirefighterVitals(AFirefighterCharacter* Firefighter)
{
	if (!Canvas || !Firefighter || !EnsureHudFont()) return;

	const float S = HudScale();
	const float RowH = 25.0f * S;
	const float W = 330.0f * S;
	const float X = 24.0f * S;
	AFireExtinguisher* Nozzle = Firefighter->bHasTruckHose ? Firefighter->EquippedExtinguisher : nullptr;

	struct FBar { const TCHAR* Label; float Ratio; FString Value; FLinearColor Color; };
	TArray<FBar> Bars;
	const float HealthRatio = Firefighter->GetHealthRatio();
	const float OxyRatio = Firefighter->GetOxygenRatio();
	Bars.Add({ TEXT("Sağlık"), HealthRatio, FString::Printf(TEXT("%%%.0f"), HealthRatio * 100.0f), HealthRatio < 0.35f ? FireHudStyle::Red : FireHudStyle::Green });
	Bars.Add({ TEXT("Oksijen"), OxyRatio, FString::Printf(TEXT("%%%.0f"), OxyRatio * 100.0f), OxyRatio < 0.30f ? FireHudStyle::Red : FireHudStyle::Blue });
	Bars.Add({ TEXT("Enerji"), Firefighter->StaminaPercent / 100.0f, FString::Printf(TEXT("%%%.0f"), Firefighter->StaminaPercent), FireHudStyle::Yellow });
	const bool bHot = Firefighter->BodyTemperature > 48.0f;
	Bars.Add({ TEXT("Isı"), (Firefighter->BodyTemperature - 37.0f) / 45.0f, FString::Printf(TEXT("%.0f°C"), Firefighter->BodyTemperature),
		Firefighter->BodyTemperature > Firefighter->MaxSafeTemperature ? FireHudStyle::Red : (bHot ? FireHudStyle::Orange : FireHudStyle::Dim) });
	if (Nozzle)
	{
		const bool bFoam = (Nozzle->AgentType == EExtinguisherAgentType::Foam);
		Bars.Add({ bFoam ? TEXT("Köpük") : TEXT("Su"), bFoam ? Nozzle->GetFoamCapacityRatio() : Nozzle->GetCapacityRatio(),
			FString::Printf(TEXT("%.0f L"), bFoam ? Nozzle->CurrentFoamCapacity : Nozzle->CurrentCapacity), FireHudStyle::White });
	}

	const float NozzleH = Nozzle ? 34.0f * S : 0.0f;
	const float H = 20.0f * S + Bars.Num() * RowH + NozzleH;
	const float Y = Canvas->SizeY - H - 24.0f * S;
	HudPanel(X, Y, W, H, HealthRatio < 0.35f ? FireHudStyle::Red : FireHudStyle::Orange);

	float RY = Y + 10.0f * S;
	for (const FBar& Bar : Bars)
	{
		HudText(X + 18.0f * S, RY, Bar.Label, 14.0f, FireHudStyle::White, false);
		HudBar(X + 92.0f * S, RY + 7.0f * S, 160.0f * S, 7.0f * S, Bar.Ratio, Bar.Color);
		HudText(X + 264.0f * S, RY, Bar.Value, 14.0f, FireHudStyle::White, true);
		RY += RowH;
	}

	if (Nozzle)
	{
		float PX = X + 18.0f * S;
		auto Pill = [&](const FString& Name, bool bOn)
		{
			const float PW = HudMeasure(Name, 13.0f, true).X + 16.0f * S;
			DrawRect(bOn ? FireHudStyle::Yellow : FireHudStyle::Track, PX, RY + 3.0f * S, PW, 22.0f * S);
			HudText(PX + 8.0f * S, RY + 5.0f * S, Name, 13.0f, bOn ? FLinearColor(0.02f, 0.02f, 0.03f, 1.0f) : FireHudStyle::Dim, true);
			PX += PW + 5.0f * S;
		};
		Pill(TEXT("Su"), Nozzle->AgentType == EExtinguisherAgentType::Water);
		Pill(TEXT("Köpük"), Nozzle->AgentType == EExtinguisherAgentType::Foam);
		Pill(TEXT("Toz"), Nozzle->AgentType == EExtinguisherAgentType::DryChemicalPowder);
		const FString Mode = !Firefighter->bHoseValveOpen ? TEXT("Vana kapalı")
			: (Nozzle->SprayPattern == ENozzleSprayPattern::FogCone ? TEXT("Sis") : TEXT("Jet"));
		HudText(X + W - 14.0f * S - HudMeasure(Mode, 13.0f, true).X, RY + 5.0f * S, Mode, 13.0f,
			Firefighter->bHoseValveOpen ? FireHudStyle::White : FireHudStyle::Red, true);
	}

	// Kalıcı tehlike durumları, panelin üstünde
	float BadgeY = Y - 34.0f * S;
	auto Badge = [&](const FString& Text, const FLinearColor& Color)
	{
		HudPanel(X, BadgeY, W, 28.0f * S, Color);
		HudText(X + 18.0f * S, BadgeY + 5.0f * S, Text, 13.0f, FireHudStyle::White, true);
		BadgeY -= 34.0f * S;
	};
	if (Firefighter->bIsHoseKinked) Badge(TEXT("Hortum kıvrıldı, basınç düştü"), FireHudStyle::Orange);

	int32 Smoldering = 0;
	for (TActorIterator<AFireActor> FIt(GetWorld()); FIt; ++FIt)
	{
		if (FIt->IsSmoldering()) ++Smoldering;
	}
	if (Smoldering > 0) Badge(FString::Printf(TEXT("Soğutulacak köz: %d"), Smoldering), FireHudStyle::Orange);

	for (TActorIterator<AFireMissionManager> MIt(GetWorld()); MIt; ++MIt)
	{
		if (MIt->StructuralIntegrityPercent < 88.0f)
		{
			Badge(FString::Printf(TEXT("Bina sağlamlığı: %%%.0f"), MIt->StructuralIntegrityPercent),
				MIt->StructuralIntegrityPercent < 45.0f ? FireHudStyle::Red : FireHudStyle::Orange);
		}
		if (MIt->BLEVEPressurePercent >= 35.0f)
		{
			Badge(FString::Printf(TEXT("Varil basıncı: %%%.0f, köpük veya tozla soğut"), MIt->BLEVEPressurePercent),
				MIt->BLEVEPressurePercent >= 70.0f ? FireHudStyle::Red : FireHudStyle::Orange);
		}
		break;
	}
}

void AFireSimulationHUD::DrawDrivingOverlay(AFireTruckVehicle* Truck)
{
	if (!Canvas || !Truck || !EnsureHudFont()) return;

	const float S = HudScale();
	const float W = 640.0f * S;
	const float H = 104.0f * S;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = Canvas->SizeY - H - 24.0f * S;
	HudPanel(X, Y, W, H, FireHudStyle::Orange);

	// Hız
	const FString Speed = FString::Printf(TEXT("%.0f"), Truck->GetSpeedKmH());
	HudText(X + 22.0f * S, Y + 6.0f * S, Speed, 38.0f, FireHudStyle::White, true);
	HudText(X + 28.0f * S + HudMeasure(Speed, 38.0f, true).X, Y + 34.0f * S, TEXT("km/sa"), 13.0f, FireHudStyle::Dim, false);

	// Kalan yol
	for (TActorIterator<AFireMissionManager> It(GetWorld()); It; ++It)
	{
		HudText(X + 190.0f * S, Y + 12.0f * S, TEXT("Olay yeri"), 13.0f, FireHudStyle::Dim, false);
		HudText(X + 190.0f * S, Y + 30.0f * S,
			It->bArrivedAtScene ? FString(TEXT("Varıldı")) : FString::Printf(TEXT("%.0f m"), It->GetDistanceToIncidentMeters()),
			20.0f, FireHudStyle::Yellow, true);
		break;
	}

	// Tanklar
	auto Tank = [&](float TY, const TCHAR* Label, float Ratio, float Liters, const FLinearColor& Color)
	{
		HudText(X + 320.0f * S, TY, Label, 13.0f, FireHudStyle::White, false);
		HudBar(X + 376.0f * S, TY + 6.0f * S, 160.0f * S, 7.0f * S, Ratio, Color);
		HudText(X + 548.0f * S, TY, FString::Printf(TEXT("%.0f L"), Liters), 13.0f, FireHudStyle::White, true);
	};
	Tank(Y + 14.0f * S, TEXT("Su"), Truck->GetWaterTankRatio(), Truck->CurrentWaterTankLiters, FireHudStyle::Blue);
	Tank(Y + 38.0f * S, TEXT("Köpük"), Truck->GetFoamTankRatio(), Truck->CurrentFoamTankLiters, FireHudStyle::White);

	const FString Keys = FString::Printf(TEXT("[V] İn   [H] Siren %s   [C] Kamera   [P] Pompa %.0f bar   [U] Hidrant %s"),
		Truck->bSirensActive ? TEXT("açık") : TEXT("kapalı"), Truck->PumpPressureBar,
		Truck->bConnectedToHydrant ? TEXT("bağlı") : TEXT("bağlı değil"));
	HudRichText(X + 22.0f * S, Y + 74.0f * S, Keys, 13.0f, FireHudStyle::White, false, true);
}

void AFireSimulationHUD::DrawObjectiveMarker(AFireMissionManager* Manager)
{
	// Yön okları yalnızca istasyonda gösterilir
	if (!Manager->bHasPriorityTargetLocation) return;
	if (!Manager->TrainingDirector && (Manager->GuidanceLevelIndex >= 2 || Manager->bLeftStation || Manager->bArrivedAtScene)) return;

	const float S = HudScale();
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	const float Dist = PlayerPawn ? FVector::Dist(PlayerPawn->GetActorLocation(), Manager->ActivePriorityTargetLocation) * 0.01f : 0.0f;
	const FVector Proj = Canvas->Project(Manager->ActivePriorityTargetLocation + FVector(0.0f, 0.0f, 75.0f));
	const bool bOnScreen = Proj.Z > 0.0f && Proj.X > 48.0f && Proj.X < Canvas->SizeX - 48.0f && Proj.Y > 110.0f && Proj.Y < Canvas->SizeY - 64.0f;
	if (!bOnScreen && Manager->GuidanceLevelIndex != 0) return;

	const FString Name = Manager->ActiveWaypointLabel.IsEmpty() ? FString(TEXT("Hedef")) : FireHudStyle::Clean(Manager->ActiveWaypointLabel);
	const FString Label = FString::Printf(TEXT("%s  %.0f m"), *Name, Dist);
	const float TextW = HudRichText(0, 0, Label, 13.0f, FireHudStyle::White, true, false);
	const float PillW = TextW + 22.0f * S;
	const float PillH = 26.0f * S;

	if (bOnScreen)
	{
		const float R = 9.0f * S;
		const float CY = Proj.Y + 5.0f * S * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.0f);
		// Aşağı bakan ok
		DrawLine(Proj.X - R, CY - R, Proj.X, CY, FireHudStyle::Orange, 3.5f * S);
		DrawLine(Proj.X + R, CY - R, Proj.X, CY, FireHudStyle::Orange, 3.5f * S);
		const float PX = FMath::Clamp(static_cast<float>(Proj.X) - PillW * 0.5f, 16.0f, Canvas->SizeX - PillW - 16.0f);
		const float PY = CY - R - PillH - 8.0f * S;
		HudPanel(PX, PY, PillW, PillH, FireHudStyle::Orange);
		HudRichText(PX + 13.0f * S, PY + 4.0f * S, Label, 13.0f, FireHudStyle::White, true, true);
		return;
	}

	// Hedef görüş dışında: ekran kenarında yön oku
	const FVector2D Center(Canvas->SizeX * 0.5f, Canvas->SizeY * 0.5f);
	FVector2D Dir(Proj.X - Center.X, Proj.Y - Center.Y);
	if (Proj.Z <= 0.0f) Dir = -Dir;
	if (!Dir.Normalize()) Dir = FVector2D(1.0f, 0.0f);

	float AX = FMath::Clamp(static_cast<float>(Center.X + Dir.X * Center.X * 0.62f), PillW * 0.5f + 40.0f * S, Canvas->SizeX - PillW * 0.5f - 40.0f * S);
	const float AY = FMath::Clamp(static_cast<float>(Center.Y + Dir.Y * Center.Y * 0.40f), Canvas->SizeY * 0.30f, Canvas->SizeY * 0.68f);
	const FVector2D Tip(AX + Dir.X * 16.0f * S, AY + Dir.Y * 16.0f * S);
	const FVector2D Side(-Dir.Y, Dir.X);
	const FVector2D A = Tip - Dir * 14.0f * S + Side * 10.0f * S;
	const FVector2D B = Tip - Dir * 14.0f * S - Side * 10.0f * S;
	DrawLine(A.X, A.Y, Tip.X, Tip.Y, FireHudStyle::Orange, 4.0f * S);
	DrawLine(B.X, B.Y, Tip.X, Tip.Y, FireHudStyle::Orange, 4.0f * S);
	const float PY = AY + 24.0f * S;
	HudPanel(AX - PillW * 0.5f, PY, PillW, PillH, FireHudStyle::Orange);
	HudRichText(AX - PillW * 0.5f + 13.0f * S, PY + 4.0f * S, Label, 13.0f, FireHudStyle::White, true, true);
}

void AFireSimulationHUD::DrawWindIndicator()
{
	const float S = HudScale();
	for (TActorIterator<AWildfireWindController> WindIt(GetWorld()); WindIt; ++WindIt)
	{
		const AWildfireWindController* Wind = *WindIt;
		// Rüzgâr altı duman perdesi
		if (Wind->DownwindSmokeVisibilityPenalty > 0.08f)
		{
			const float Veil = FMath::Clamp(Wind->DownwindSmokeVisibilityPenalty * 0.52f, 0.0f, 0.55f);
			DrawRect(FLinearColor(0.14f, 0.13f, 0.12f, Veil), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
		}

		const bool bInSmoke = Wind->DownwindSmokeVisibilityPenalty > 0.25f;
		const float W = 236.0f * S;
		const float H = 70.0f * S;
		const float X = Canvas->SizeX - W - 24.0f * S;
		const float Y = 24.0f * S;
		const FLinearColor Accent = Wind->bIsGustActive ? FireHudStyle::Red : FireHudStyle::Orange;
		HudPanel(X, Y, W, H, Accent);

		const FVector Dir = Wind->WindDirection.GetSafeNormal2D();
		const FVector2D C(X + 40.0f * S, Y + H * 0.5f);
		const FVector2D D(Dir.X, Dir.Y);
		const FVector2D Tip = C + D * 18.0f * S;
		const FVector2D Tail = C - D * 18.0f * S;
		const FVector2D Side(-D.Y, D.X);
		const FVector2D A = Tip - D * 11.0f * S + Side * 8.0f * S;
		const FVector2D B = Tip - D * 11.0f * S - Side * 8.0f * S;
		DrawLine(Tail.X, Tail.Y, Tip.X, Tip.Y, FireHudStyle::Yellow, 3.0f * S);
		DrawLine(A.X, A.Y, Tip.X, Tip.Y, FireHudStyle::Yellow, 3.0f * S);
		DrawLine(B.X, B.Y, Tip.X, Tip.Y, FireHudStyle::Yellow, 3.0f * S);

		HudText(X + 76.0f * S, Y + 10.0f * S, FString::Printf(TEXT("%.0f km/sa  %s"), Wind->CurrentWindSpeedKmH, *Wind->GetWindCompassLabel()), 17.0f, FireHudStyle::White, true);
		HudText(X + 76.0f * S, Y + 40.0f * S, bInSmoke ? TEXT("Duman altındasın") : (Wind->bIsGustActive ? TEXT("Sert esinti") : TEXT("Rüzgâr")),
			13.0f, bInSmoke ? FireHudStyle::Yellow : FireHudStyle::Dim, bInSmoke);
		break;
	}
}

void AFireSimulationHUD::DrawThermalOverlay(AFirefighterCharacter* Firefighter)
{
	if (!Canvas || !GetWorld() || !Firefighter || !EnsureHudFont()) return;

	const float S = HudScale();
	// Sıcaklık skalası
	const float ScaleW = 14.0f * S;
	const float ScaleH = 220.0f * S;
	const float ScaleX = Canvas->SizeX - 44.0f * S;
	const float ScaleY = Canvas->SizeY * 0.34f;
	DrawRect(FireHudStyle::Panel, ScaleX - 62.0f * S, ScaleY - 34.0f * S, 96.0f * S, ScaleH + 48.0f * S);
	HudText(ScaleX - 54.0f * S, ScaleY - 28.0f * S, TEXT("TERMAL"), 13.0f, FireHudStyle::Yellow, true);
	const int32 Bands = 22;
	const float BandH = ScaleH / Bands;
	for (int32 b = 0; b < Bands; ++b)
	{
		const float T = 1.0f - static_cast<float>(b) / (Bands - 1);
		const FLinearColor Col = (T < 0.5f)
			? FMath::Lerp(FLinearColor(0.03f, 0.02f, 0.18f, 1.0f), FLinearColor(0.90f, 0.20f, 0.10f, 1.0f), T * 2.0f)
			: FMath::Lerp(FLinearColor(0.90f, 0.20f, 0.10f, 1.0f), FLinearColor(1.0f, 0.97f, 0.76f, 1.0f), (T - 0.5f) * 2.0f);
		DrawRect(Col, ScaleX, ScaleY + b * BandH, ScaleW, BandH + 0.5f);
	}
	HudText(ScaleX - 54.0f * S, ScaleY, TEXT("800°C"), 12.0f, FireHudStyle::White, false);
	HudText(ScaleX - 54.0f * S, ScaleY + ScaleH * 0.48f, TEXT("350°C"), 12.0f, FireHudStyle::White, false);
	HudText(ScaleX - 54.0f * S, ScaleY + ScaleH - 14.0f * S, TEXT("20°C"), 12.0f, FireHudStyle::White, false);

	// Nişan noktasının sıcaklığı
	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;
	HudText(CX + 20.0f * S, CY - 9.0f * S, FString::Printf(TEXT("%.0f°C"), Firefighter->ThermalSpotTemperatureC), 14.0f, FireHudStyle::White, true);

	// Dumanın arkasındaki yangınlar ve közler. Yazı yalnızca yakındakilerde
	for (TActorIterator<AFireActor> It(GetWorld()); It; ++It)
	{
		if (It->IsExtinguished()) continue;
		const float DistM = FVector::Dist(Firefighter->GetActorLocation(), It->GetActorLocation()) * 0.01f;
		if (DistM > 32.0f) continue;
		const FVector P = Canvas->Project(It->GetActorLocation() + FVector(0, 0, 50.0f));
		if (P.Z <= 0.0f) continue;
		const bool bSmolder = It->IsSmoldering();
		const float R = 5.0f * S;
		DrawRect(bSmolder ? FireHudStyle::Yellow : FireHudStyle::Red, P.X - R, P.Y - R, R * 2.0f, R * 2.0f);
		if (DistM < 12.0f)
		{
			HudText(P.X + 10.0f * S, P.Y - 8.0f * S, bSmolder
				? FString::Printf(TEXT("Köz %.0f°C"), It->EmberHeatCelsius)
				: FString::Printf(TEXT("%.0f°C"), It->TemperatureCelsius), 12.0f, FireHudStyle::White, true);
		}
	}

	// Kurtarılmamış siviller
	for (TActorIterator<ACivilianVictim> It(GetWorld()); It; ++It)
	{
		if (It->bIsRescued) continue;
		const float DistM = FVector::Dist(Firefighter->GetActorLocation(), It->GetActorLocation()) * 0.01f;
		if (DistM > 32.0f) continue;
		const FVector P = Canvas->Project(It->GetActorLocation() + FVector(0, 0, 40.0f));
		if (P.Z <= 0.0f) continue;
		const float R = 6.0f * S;
		DrawRect(FireHudStyle::Green, P.X - R, P.Y - R, R * 2.0f, R * 2.0f);
		HudText(P.X + 11.0f * S, P.Y - 8.0f * S, FString::Printf(TEXT("Sivil  %.0f m"), DistM), 13.0f, FireHudStyle::White, true);
	}
}

void AFireSimulationHUD::DrawCrosshair()
{
	if (!Canvas) return;
	const float S = HudScale();
	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;
	const float R = 2.5f * S;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.45f), CX - R - 1.0f, CY - R - 1.0f, R * 2.0f + 2.0f, R * 2.0f + 2.0f);
	DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.90f), CX - R, CY - R, R * 2.0f, R * 2.0f);
}

// ----------------- GÖREV SONU -----------------

void AFireSimulationHUD::GoToMainMenu()
{
	UGameplayStatics::SetGamePaused(GetWorld(), false);
	if (UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance()))
	{
		GI->ReturnToMainMenu();
		return;
	}
	UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("/Game/FireSimulation/Levels/Lvl_MainMenu")));
}

void AFireSimulationHUD::DrawMissionEndScreen(AFireMissionManager* Manager, bool bVictory)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!Canvas || !Manager || !PC || !EnsureHudFont()) return;

	// Tuşlar: ESC menü, R tekrar, Enter başarıda menü ve başarısızlıkta tekrar
	const bool bEnter = PC->WasInputKeyJustPressed(EKeys::Enter);
	if (PC->WasInputKeyJustPressed(EKeys::R) || (bEnter && !bVictory))
	{
		Manager->RestartCurrentScenario();
		return;
	}
	if (PC->WasInputKeyJustPressed(EKeys::Escape) || bEnter)
	{
		GoToMainMenu();
		return;
	}

	PC->bShowMouseCursor = true;
	float MouseX = -1.0f, MouseY = -1.0f;
	PC->GetMousePosition(MouseX, MouseY);
	const bool bClick = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);

	const float S = HudScale();
	const FLinearColor Accent = bVictory ? FireHudStyle::Green : FireHudStyle::Red;

	// Yalnızca bu görevde anlamı olan satırlar
	struct FLine { FString Label; FString Value; FLinearColor Color; };
	TArray<FLine> Results;
	TArray<FLine> Mistakes;
	auto AddLine = [](TArray<FLine>& List, const FString& Label, const FString& Value, const FLinearColor& Color)
	{
		FLine Line;
		Line.Label = Label;
		Line.Value = Value;
		Line.Color = Color;
		List.Add(Line);
	};
	auto Clock = [](float Seconds)
	{
		const int32 Total = FMath::Max(0, FMath::RoundToInt(Seconds));
		return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
	};
	auto DoneColor = [](bool bDone) { return bDone ? FireHudStyle::Green : FireHudStyle::Yellow; };

	AddLine(Results, TEXT("Süre"), Clock(Manager->ElapsedTime), FireHudStyle::White);
	if (Manager->ArrivalTimeSeconds > 0.0f) AddLine(Results, TEXT("Olay yerine varış"), Clock(Manager->ArrivalTimeSeconds), FireHudStyle::White);
	if (Manager->TotalFires > 0) AddLine(Results, TEXT("Söndürülen yangın"), FString::Printf(TEXT("%d / %d"), Manager->ExtinguishedFires, Manager->TotalFires), DoneColor(Manager->ExtinguishedFires >= Manager->TotalFires));
	if (Manager->TotalCivilians > 0) AddLine(Results, TEXT("Kurtarılan sivil"), FString::Printf(TEXT("%d / %d"), Manager->RescuedCivilians, Manager->TotalCivilians), DoneColor(Manager->RescuedCivilians >= Manager->TotalCivilians));
	if (Manager->TotalForestAnimals > 0) AddLine(Results, TEXT("Kurtarılan hayvan"), FString::Printf(TEXT("%d / %d"), Manager->RescuedForestAnimals, Manager->TotalForestAnimals), DoneColor(Manager->RescuedForestAnimals >= Manager->TotalForestAnimals));
	if (Manager->bRequiresCatRescue) AddLine(Results, TEXT("Kedi"), Manager->bCatRescued ? TEXT("Kurtarıldı") : TEXT("Kurtarılamadı"), DoneColor(Manager->bCatRescued));
	if (Manager->bRequiresVehicleExtrication) AddLine(Results, TEXT("Sıkışan sürücü"), Manager->bVehicleDoorCut ? TEXT("Çıkarıldı") : TEXT("Çıkarılamadı"), DoneColor(Manager->bVehicleDoorCut));
	if (Manager->ElectricPanelActor) AddLine(Results, TEXT("Elektrik"), Manager->bElectricCut ? TEXT("Kesildi") : TEXT("Açık kaldı"), DoneColor(Manager->bElectricCut));
	if (Manager->GasValveActor) AddLine(Results, TEXT("Doğalgaz"), Manager->bGasCut ? TEXT("Kesildi") : TEXT("Açık kaldı"), DoneColor(Manager->bGasCut));
	if (Manager->TotalWaterUsedLiters >= 1.0f) AddLine(Results, TEXT("Harcanan su"), FString::Printf(TEXT("%.0f L"), Manager->TotalWaterUsedLiters), FireHudStyle::White);
	if (Manager->TotalFoamUsedLiters >= 1.0f) AddLine(Results, TEXT("Harcanan köpük"), FString::Printf(TEXT("%.0f L"), Manager->TotalFoamUsedLiters), FireHudStyle::White);

	auto AddMistake = [&](const TCHAR* Label, int32 Count)
	{
		if (Count > 0) AddLine(Mistakes, Label, FString::FromInt(Count), FireHudStyle::Red);
	};
	AddMistake(TEXT("Yanlış söndürme maddesi"), Manager->WrongAgentMistakeCount);
	AddMistake(TEXT("Yanlış görev sırası"), Manager->SequenceViolationCount);
	AddMistake(TEXT("Yeniden tutuşan yangın"), Manager->ReignitionEventsCount);
	AddMistake(TEXT("Patlayan varil"), Manager->BLEVEExplosionsCount);

	const bool bTraining = Manager->TrainingDirector != nullptr;

	// Ölçüler: solda sonuçlar, sağda puan ve hatalar
	const float RowH = 27.0f * S;
	const float Pad = 34.0f * S;
	const float HeadH = 118.0f * S;
	const float RankH = bTraining || !bVictory ? 0.0f : 74.0f * S;
	const float StarsH = bTraining ? 0.0f : 4.0f * RowH + 14.0f * S;
	const float FootH = 92.0f * S + RankH;
	const float RightH = 118.0f * S + StarsH + (1 + FMath::Max(1, Mistakes.Num())) * RowH;
	const float BodyH = FMath::Max(Results.Num() * RowH, RightH);
	const float W = 880.0f * S;
	const float H = HeadH + BodyH + FootH;
	const float X = (Canvas->SizeX - W) * 0.5f;
	const float Y = (Canvas->SizeY - H) * 0.5f;

	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.62f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
	DrawRect(FLinearColor(0.012f, 0.020f, 0.042f, 0.95f), X, Y, W, H);
	DrawRect(Accent, X, Y, W, 5.0f * S);

	// Başlık
	HudText(X + Pad, Y + 24.0f * S, bTraining ? TEXT("EĞİTİM TAMAMLANDI") : (bVictory ? TEXT("GÖREV TAMAMLANDI") : TEXT("GÖREV BAŞARISIZ")), 32.0f, FireHudStyle::White, true);
	const FString Scenario = FireHudStyle::Clean(Manager->GetScenarioDisplayName());
	const FString Sub = (bVictory || Manager->FailureReason.IsEmpty()) ? Scenario : FireHudStyle::Clean(Manager->FailureReason);
	HudText(X + Pad, Y + 74.0f * S, Sub, 16.0f, bVictory ? FireHudStyle::Dim : FireHudStyle::Yellow, false);

	auto DrawLine2 = [&](const FLine& Line, float LX, float LY, float LW)
	{
		HudText(LX, LY, Line.Label, 15.0f, FireHudStyle::White, false);
		HudText(LX + LW - HudMeasure(Line.Value, 15.0f, true).X, LY, Line.Value, 15.0f, Line.Color, true);
		DrawRect(FireHudStyle::Track, LX, LY + RowH - 4.0f * S, LW, 1.0f);
	};

	const float BodyY = Y + HeadH;
	const float LeftW = 440.0f * S;
	float RowY = BodyY;
	for (const FLine& Line : Results)
	{
		DrawLine2(Line, X + Pad, RowY, LeftW);
		RowY += RowH;
	}

	// Puan
	const float RX = X + Pad + LeftW + 44.0f * S;
	const float RW = X + W - Pad - RX;
	if (bTraining)
	{
		HudText(RX, BodyY, TEXT("SENARYOLAR"), 13.0f, FireHudStyle::Dim, true);
		HudText(RX, BodyY + 16.0f * S, TEXT("Açıldı"), 40.0f, FireHudStyle::Green, true);
		HudText(RX, BodyY + 84.0f * S, TEXT("Ana menüden görevini seç"), 15.0f, FireHudStyle::White, false);
	}
	else
	{
		HudText(RX, BodyY, TEXT("PUAN"), 13.0f, FireHudStyle::Dim, true);
		HudText(RX, BodyY + 16.0f * S, FString::FromInt(Manager->TotalScore), 44.0f, FireHudStyle::Yellow, true);
	}
	if (bVictory && !bTraining)
	{
		const UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance());
		if (GI && Manager->ActiveScenarioData)
		{
			// Sonuç bu ekrandan önce kaydedilir; en iyi puan bu puana eşitse rekor budur
			const int32 Best = GI->GetBestScore(Manager->ActiveScenarioData->ScenarioId);
			const bool bRecord = Manager->TotalScore >= Best;
			HudText(RX, BodyY + 84.0f * S, bRecord ? FString(TEXT("En iyi puanın")) : FString::Printf(TEXT("En iyi puanın: %d"), Best),
				15.0f, bRecord ? FireHudStyle::Green : FireHudStyle::Dim, bRecord);
		}
	}

	// Yıldızlar: puanın yanında büyük, altında koşullarıyla
	float MY = BodyY + 118.0f * S;
	if (!bTraining)
	{
		const float Big = 44.0f * S;
		const int32 Earned = Manager->GetEarnedStars();
		HudText(RX, MY, TEXT("YILDIZLAR"), 13.0f, FireHudStyle::Dim, true);
		MY += RowH;
		for (int32 i = 0; i < 3; ++i)
		{
			HudStar(RX + RW - (3 - i) * (Big + 4.0f * S), BodyY + 14.0f * S, Big, i < Earned);

			const bool bGot = Manager->IsStarEarned(i);
			HudStar(RX, MY, 19.0f * S, bGot);
			HudText(RX + 28.0f * S, MY, AFireMissionManager::GetStarGoal(i), 15.0f, bGot ? FireHudStyle::White : FireHudStyle::Dim, false);
			MY += RowH;
		}
		MY += 14.0f * S;
	}

	// Hatalar
	HudText(RX, MY, TEXT("HATALAR"), 13.0f, FireHudStyle::Dim, true);
	MY += RowH;
	if (Mistakes.Num() == 0)
	{
		HudText(RX, MY, TEXT("Hata yapmadın"), 15.0f, FireHudStyle::Green, false);
	}
	for (const FLine& Line : Mistakes)
	{
		DrawLine2(Line, RX, MY, RW);
		MY += RowH;
	}

	// Rütbe: bu görevin kazancı çubukta sarı görünür
	const UFireSimGameInstance* Career = Cast<UFireSimGameInstance>(GetGameInstance());
	if (RankH > 0.0f && Career)
	{
		const float RankY = Y + HeadH + BodyH + 14.0f * S;
		const float BarW = W - Pad * 2.0f;
		const int32 Points = Career->ServicePoints;
		const int32 Rank = UFireSimGameInstance::GetRankIndex(Points);
		const bool bPromoted = Rank > UFireSimGameInstance::GetRankIndex(Career->ServicePointsBeforeMission);
		const int32 Next = UFireSimGameInstance::GetRankStart(Rank + 1);
		const FString Name = UFireSimGameInstance::GetRankName(Rank);
		HudText(X + Pad, RankY, bPromoted ? FString::Printf(TEXT("Yeni rütben: %s"), *Name) : Name, 18.0f, bPromoted ? FireHudStyle::Green : FireHudStyle::White, true);

		const FString Amount = Next < 0 ? FString::Printf(TEXT("%d puan"), Points)
			: FString::Printf(TEXT("%d / %d   %s"), Points, Next, *UFireSimGameInstance::GetRankName(Rank + 1));
		HudText(X + Pad + BarW - HudMeasure(Amount, 14.0f, false).X, RankY + 4.0f * S, Amount, 14.0f, FireHudStyle::Dim, false);

		const float After = UFireSimGameInstance::GetRankProgress(Points);
		const float Before = bPromoted ? 0.0f : UFireSimGameInstance::GetRankProgress(Career->ServicePointsBeforeMission);
		const float BarY = RankY + 32.0f * S;
		DrawRect(FireHudStyle::Track, X + Pad, BarY, BarW, 8.0f * S);
		DrawRect(FireHudStyle::Yellow, X + Pad, BarY, BarW * After, 8.0f * S);
		DrawRect(FireHudStyle::Orange, X + Pad, BarY, BarW * Before, 8.0f * S);
	}

	// Düğmeler: ana seçenek sarı
	const float BtnH = 46.0f * S;
	const float BtnY = Y + H - BtnH - 24.0f * S;
	const float Gap = 14.0f * S;
	const float BtnW = (W - Pad * 2.0f - Gap * 2.0f) / 3.0f;
	auto Button = [&](int32 Index, const FString& Label, const FString& Key, bool bMain)
	{
		const float BX = X + Pad + Index * (BtnW + Gap);
		const bool bHover = MouseX >= BX && MouseX <= BX + BtnW && MouseY >= BtnY && MouseY <= BtnY + BtnH;
		DrawRect(bMain ? FireHudStyle::Yellow : FireHudStyle::Track, BX, BtnY, BtnW, BtnH);
		if (bHover)
		{
			DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.16f), BX, BtnY, BtnW, BtnH);
			DrawRect(FireHudStyle::Orange, BX, BtnY + BtnH - 4.0f * S, BtnW, 4.0f * S);
		}
		const FLinearColor TextColor = bMain ? FLinearColor(0.02f, 0.02f, 0.03f, 1.0f) : FireHudStyle::White;
		const FVector2D LabelDim = HudMeasure(Label, 17.0f, true);
		const float KeyW = Key.IsEmpty() ? 0.0f : (HudMeasure(Key, 12.0f, true).X + 10.0f * S);
		const float TX = BX + (BtnW - LabelDim.X - KeyW) * 0.5f;
		HudText(TX, BtnY + (BtnH - LabelDim.Y) * 0.5f, Label, 17.0f, TextColor, true);
		if (!Key.IsEmpty())
		{
			HudText(TX + LabelDim.X + 10.0f * S, BtnY + (BtnH - HudMeasure(Key, 12.0f, true).Y) * 0.5f, Key, 12.0f, bMain ? TextColor : FireHudStyle::Dim, true);
		}
		return bHover && bClick;
	};
	const bool bMenu = Button(bVictory ? 0 : 1, TEXT("Ana menü"), bVictory ? TEXT("ENTER") : TEXT("ESC"), bVictory);
	const bool bRetry = Button(bVictory ? 1 : 0, TEXT("Tekrar oyna"), TEXT("R"), !bVictory);
	const bool bQuit = Button(2, TEXT("Oyundan çık"), TEXT(""), false);

	if (bMenu)
	{
		GoToMainMenu();
	}
	else if (bRetry)
	{
		Manager->RestartCurrentScenario();
	}
	else if (bQuit)
	{
		UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
	}
}
