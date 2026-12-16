// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireSimulationHUD.h"
#include "FireMissionManager.h"
#include "FireSimGameInstance.h"
#include "Scenarios/ScenarioDataAsset.h"
#include "Scenarios/ScenarioIntroDirector.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void AFireSimulationHUD::DrawScenarioSelectionMenu(AFireMissionManager* Manager)
{
	if (!Canvas || !Manager || !GetWorld()) return;
	EnsureUITexturesLoaded();

	UFireSimGameInstance* GI = Cast<UFireSimGameInstance>(GetGameInstance());
	if (!GI) return;
	if (GI->RegisteredScenarios.Num() == 0)
	{
		GI->RefreshScenarioCatalog();
	}

	APlayerController* PC = GetOwningPlayerController();
	float MouseX = 0.0f, MouseY = 0.0f;
	bool bClick = false;
	if (PC)
	{
		PC->bShowMouseCursor = true;
		PC->GetMousePosition(MouseX, MouseY);
		bClick = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	}

	UFont* LargeFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : LargeFont;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : MedFont;
	if (!MedFont) return;

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	const float DT = GetWorld()->GetDeltaSeconds();

	// Yükleme ekranı geçişi (fade-out + ipucu metni)
	if (bLaunchingScenario && PendingLaunchScenario)
	{
		LaunchFadeTimer += FMath::Max(DT, 0.016f);
		const float Alpha = FMath::Clamp(LaunchFadeTimer / 0.85f, 0.0f, 1.0f);
		DrawRect(FLinearColor(0.01f, 0.014f, 0.024f, Alpha), 0.0f, 0.0f, W, H);

		if (Alpha > 0.35f)
		{
			const FString LoadTitle = FString::Printf(TEXT("OPERASYON YUKLENIYOR: %s"), *PendingLaunchScenario->ScenarioName.ToString().ToUpper());
			float TW = 0.0f, TH = 0.0f;
			Canvas->StrLen(LargeFont ? LargeFont : MedFont, LoadTitle, TW, TH);
			FCanvasTextItem T1(FVector2D((W - TW) * 0.5f, H * 0.44f), FText::FromString(LoadTitle), LargeFont ? LargeFont : MedFont, FLinearColor(1.0f, 0.72f, 0.22f, Alpha));
			Canvas->DrawItem(T1);

			Canvas->StrLen(SmallFont, LoadingTipText, TW, TH);
			FCanvasTextItem T2(FVector2D((W - TW) * 0.5f, H * 0.53f), FText::FromString(LoadingTipText), SmallFont, FLinearColor(0.85f, 0.90f, 0.96f, Alpha));
			Canvas->DrawItem(T2);

			// İnce yükleme çubuğu
			const float BarW = FMath::Min(520.0f, W * 0.5f);
			DrawRect(FLinearColor(0.12f, 0.16f, 0.22f, Alpha), (W - BarW) * 0.5f, H * 0.60f, BarW, 5.0f);
			DrawRect(FLinearColor(1.0f, 0.42f, 0.10f, Alpha), (W - BarW) * 0.5f, H * 0.60f, BarW * Alpha, 5.0f);
		}

		if (LaunchFadeTimer >= 0.95f)
		{
			UScenarioDataAsset* ToLaunch = PendingLaunchScenario;
			bLaunchingScenario = false;
			PendingLaunchScenario = nullptr;
			LaunchFadeTimer = 0.0f;
			GI->SelectAndLaunchScenario(ToLaunch, MenuSelectedDifficulty);
		}
		return;
	}

	// Senaryo Seçim / Ayarlar sekmelerinde tam çerçeve (Ana Menü kendi 3-kolonlu dokulu Kiosk temasını çizer!)
	if (ActiveMenuTab != EMainMenuTab::Home)
	{
		DrawTacticalPanel(24.0f, 24.0f, W - 48.0f, H - 48.0f,
			FLinearColor(0.46f, 0.08f, 0.07f, 0.96f),
			FLinearColor(0.96f, 0.36f, 0.12f, 1.0f),
			TEXT("112 OPERASYON MERKEZI  —  SENARYO VE KONFIGURASYON"), 34.0f);
	}

	auto DrawBtn = [&](float BX, float BY, float BW, float BH, const FString& Label, const FLinearColor& BaseCol, const FLinearColor& Accent, TFunction<void()> OnClick)
	{
		const bool bHov = (MouseX >= BX && MouseX <= BX + BW && MouseY >= BY && MouseY <= BY + BH);
		const FLinearColor Fill = bHov ? (BaseCol * 1.32f) : BaseCol;
		// Metalik dış kenarlık + koyu bevel + renkli plaka (Referans Görsel 4 buton stili)
		DrawRect(bHov ? FLinearColor(0.85f, 0.90f, 0.96f, 0.95f) : FLinearColor(0.36f, 0.42f, 0.50f, 0.92f), BX - 2.0f, BY - 2.0f, BW + 4.0f, BH + 4.0f);
		DrawRect(FLinearColor(0.04f, 0.05f, 0.08f, 0.98f), BX, BY, BW, BH);
		DrawRect(Fill, BX + 2.0f, BY + 2.0f, BW - 4.0f, BH - 4.0f);
		// Sol kalkan rozet şeridi
		DrawRect(Accent, BX + 2.0f, BY + 2.0f, bHov ? 10.0f : 7.0f, BH - 4.0f);
		DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, bHov ? 0.40f : 0.18f), BX + 2.0f, BY + 2.0f, BW - 4.0f, 2.0f);

		float TW = 0.0f, TH = 0.0f;
		Canvas->StrLen(MedFont, Label, TW, TH);
		FCanvasTextItem Txt(FVector2D(BX + 24.0f, BY + (BH - TH) * 0.5f), FText::FromString(Label), MedFont, FLinearColor::White);
		Canvas->DrawItem(Txt);
		if (bHov && bClick) OnClick();
	};

	auto DrawWrapped = [&](const FString& Text, float StartX, float StartY, float MaxW, UFont* Font, const FLinearColor& Col, float LineH = 20.0f) -> float
	{
		TArray<FString> Words;
		Text.ParseIntoArrayWS(Words);
		FString Line;
		float CY = StartY;
		for (const FString& Word : Words)
		{
			FString Test = Line.IsEmpty() ? Word : (Line + TEXT(" ") + Word);
			float TW = 0.0f, TH = 0.0f;
			Canvas->StrLen(Font, Test, TW, TH);
			if (TW > MaxW && !Line.IsEmpty())
			{
				FCanvasTextItem L(FVector2D(StartX, CY), FText::FromString(Line), Font, Col);
				Canvas->DrawItem(L);
				CY += LineH;
				Line = Word;
			}
			else
			{
				Line = Test;
			}
		}
		if (!Line.IsEmpty())
		{
			FCanvasTextItem L(FVector2D(StartX, CY), FText::FromString(Line), Font, Col);
			Canvas->DrawItem(L);
			CY += LineH;
		}
		return CY;
	};

	// ======================== 1. ANA MENÜ / BAŞLANGIÇ EKRANI (REFERANS GÖRSEL 2: 112 ACİL YARDIM KİOSKU TEMASI) ========================
	if (ActiveMenuTab == EMainMenuTab::Home)
	{
		// Hafif sinematik koyu vinyet (canlı 3D itfaiye sahnesi arka planda görünür!)
		DrawRect(FLinearColor(0.01f, 0.014f, 0.022f, 0.62f), 0.0f, 0.0f, W, H);

		// 1. ÜST GENİŞ "EMERGENCY ALERT" KOMUTA BANNER'I + 3'LÜ KALKAN AMBLEMİ
		const float BanW = FMath::Min(1160.0f, W - 48.0f);
		const float BanH = 128.0f;
		const float BanX = (W - BanW) * 0.5f;
		const float BanY = 22.0f;
		if (TexAlertBanner)
		{
			DrawUITexture(TexAlertBanner, BanX, BanY, BanW, BanH);
		}
		else
		{
			DrawTacticalPanel(BanX, BanY, BanW, BanH, FLinearColor(0.56f, 0.08f, 0.07f, 0.96f), FLinearColor(1.0f, 0.35f, 0.14f, 1.0f));
		}

		FCanvasTextItem BanTop(FVector2D(BanX + 275.0f, BanY + 18.0f), FText::FromString(TEXT("EMERGENCY ALERT  |  112 ACIL MUDAHALE KOMUTA MERKEZI")), LargeFont ? LargeFont : MedFont, FLinearColor::White);
		BanTop.Scale = FVector2D(1.15f, 1.15f);
		Canvas->DrawItem(BanTop);

		FCanvasTextItem BanSub(FVector2D(BanX + 275.0f, BanY + 76.0f), FText::FromString(TEXT("FLAMEGUARD ITFAIYE VE KURTARMA SIMULASYONU  —  5 OZGUN SENARYO  |  UE 5.8")), MedFont, FLinearColor(0.95f, 0.78f, 0.32f));
		Canvas->DrawItem(BanSub);

		// 2. SOL KOLON: "EMERGENCY ASSISTANCE KIOSK" (METALİK ÇERÇEVE + 4 PARLAK KALKANLI BUTON)
		const float ContentY = BanY + BanH + 20.0f;
		const float ContentH = FMath::Max(440.0f, H - ContentY - 34.0f);
		const float KioskW = FMath::Min(440.0f, W * 0.34f);
		const float KioskX = BanX;
		if (TexKioskFrame)
		{
			DrawUITexture(TexKioskFrame, KioskX, ContentY, KioskW, ContentH);
		}
		else
		{
			DrawTacticalPanel(KioskX, ContentY, KioskW, ContentH, FLinearColor(0.08f, 0.20f, 0.36f, 0.96f), FLinearColor(0.28f, 0.72f, 1.0f, 1.0f));
		}

		FCanvasTextItem KioskHdr(FVector2D(KioskX + 26.0f, ContentY + 20.0f), FText::FromString(TEXT("112 KOMUTA KIOSKU")), MedFont, FLinearColor(0.85f, 0.95f, 1.0f));
		Canvas->DrawItem(KioskHdr);

		auto DrawKioskBtn = [&](float BY, UTexture2D* BtnTex, const FString& Title, const FString& Sub, const FLinearColor& FallbackCol, TFunction<void()> OnClick)
		{
			const float BX = KioskX + 24.0f;
			const float BW = KioskW - 48.0f;
			const float BH = FMath::Clamp((ContentH - 130.0f) / 4.2f, 64.0f, 82.0f);
			const bool bHov = (MouseX >= BX && MouseX <= BX + BW && MouseY >= BY && MouseY <= BY + BH);
			if (BtnTex)
			{
				DrawUITexture(BtnTex, BX, BY, BW, BH, bHov ? FLinearColor(1.24f, 1.24f, 1.24f, 1.0f) : FLinearColor::White);
			}
			else
			{
				DrawRect(bHov ? (FallbackCol * 1.3f) : FallbackCol, BX, BY, BW, BH);
			}
			FCanvasTextItem T1(FVector2D(BX + 76.0f, BY + 14.0f), FText::FromString(Title), MedFont, FLinearColor::White);
			Canvas->DrawItem(T1);
			FCanvasTextItem T2(FVector2D(BX + 76.0f, BY + 40.0f), FText::FromString(Sub), SmallFont, FLinearColor(0.86f, 0.92f, 0.98f));
			Canvas->DrawItem(T2);
			if (bHov && bClick) OnClick();
		};

		const float BtnStep = FMath::Clamp((ContentH - 105.0f) / 4.0f, 76.0f, 96.0f);
		const float FirstBtnY = ContentY + 74.0f;

		DrawKioskBtn(FirstBtnY, TexBtnNavy, TEXT("SENARYO SECIMI (5)"), TEXT("Orman, Kedi, Apartman, Kaza, Fabrika"), FLinearColor(0.08f, 0.24f, 0.48f, 0.95f), [&]() {
			ActiveMenuTab = EMainMenuTab::ScenarioSelect;
		});

		DrawKioskBtn(FirstBtnY + BtnStep, TexBtnFire, TEXT("HIZLI BASLAT"), TEXT("Orman Yangini — Aninda Operasyon"), FLinearColor(0.68f, 0.24f, 0.06f, 0.95f), [&]() {
			if (GI->RegisteredScenarios.Num() > 0)
			{
				PendingLaunchScenario = GI->RegisteredScenarios[0];
				bLaunchingScenario = true;
				LaunchFadeTimer = 0.0f;
				LoadingTipText = TEXT("Ipucu: Aractan [R] ile hortum cekin, ikinci [R] ile yere birakin!");
			}
		});

		DrawKioskBtn(FirstBtnY + BtnStep * 2.0f, TexBtnGreen, TEXT("AYARLAR & KONTROL"), TEXT("Grafik, Ses Seviyesi, Sinematik"), FLinearColor(0.08f, 0.42f, 0.22f, 0.95f), [&]() {
			ActiveMenuTab = EMainMenuTab::Settings;
		});

		DrawKioskBtn(FirstBtnY + BtnStep * 3.0f, TexBtnRed, TEXT("SIMULASYONDAN CIKIS"), TEXT("Oturumu guvenli kapat"), FLinearColor(0.58f, 0.10f, 0.10f, 0.95f), [&]() {
			UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
		});

		// 3. SAĞ KOLON: "SURVIVAL STEPS" + "MEDICAL EMERGENCY" (REFERANS GÖRSEL 2 ÇİFT KARTI)
		const float RightX = KioskX + KioskW + 22.0f;
		const float RightTotalW = BanW - KioskW - 22.0f;
		const float CardW = (RightTotalW - 18.0f) * 0.5f;
		const float CardH = FMath::Min(ContentH, 440.0f);

		if (CardW > 220.0f)
		{
			// Kart A: SURVIVAL STEPS (Operasyon Adımları)
			if (TexSurvivalCard)
			{
				DrawUITexture(TexSurvivalCard, RightX, ContentY, CardW, CardH);
			}
			FCanvasTextItem SHdr(FVector2D(RightX + 24.0f, ContentY + 20.0f), FText::FromString(TEXT("OPERASYON ADIMLARI")), MedFont, FLinearColor(0.35f, 0.95f, 1.0f));
			Canvas->DrawItem(SHdr);
			FCanvasTextItem S1(FVector2D(RightX + 84.0f, ContentY + CardH * 0.24f), FText::FromString(TEXT("1. Olay Yerine Intikal\n[E] Araca bin, yesil oklari izle")), SmallFont, FLinearColor::White);
			Canvas->DrawItem(S1);
			FCanvasTextItem S2(FVector2D(RightX + 84.0f, ContentY + CardH * 0.48f), FText::FromString(TEXT("2. Hortum & Merdiven\n[R] Cek/Birak/Al  |  [K] Merdiven")), SmallFont, FLinearColor::White);
			Canvas->DrawItem(S2);
			FCanvasTextItem S3(FVector2D(RightX + 84.0f, ContentY + CardH * 0.72f), FText::FromString(TEXT("3. Sondur & Tahliye Et\nTum alevleri sondur, canlari kurtar")), SmallFont, FLinearColor::White);
			Canvas->DrawItem(S3);

			// Kart B: MEDICAL EMERGENCY (Acil Güvenlik & 112)
			const float MedX = RightX + CardW + 18.0f;
			if (TexMedicalCard)
			{
				DrawUITexture(TexMedicalCard, MedX, ContentY, CardW, CardH);
			}
			FCanvasTextItem MHdr(FVector2D(MedX + 24.0f, ContentY + 20.0f), FText::FromString(TEXT("ACIL GUVENLIK PROTOKOLU")), MedFont, FLinearColor(1.0f, 0.92f, 0.88f));
			Canvas->DrawItem(MHdr);
			FCanvasTextItem M1(FVector2D(MedX + 84.0f, ContentY + CardH * 0.23f), FText::FromString(TEXT("Saglik & Isi Takibi\nSaglik 0 olursa gorev kaybedilir")), SmallFont, FLinearColor::White);
			Canvas->DrawItem(M1);
			FCanvasTextItem M2(FVector2D(MedX + 84.0f, ContentY + CardH * 0.46f), FText::FromString(TEXT("SCBA Oksijen Rezervi\n[Ctrl] Egil! Oksijen 0 = Yenilgi")), SmallFont, FLinearColor::White);
			Canvas->DrawItem(M2);
			FCanvasTextItem M3(FVector2D(MedX + 84.0f, ContentY + CardH * 0.69f), FText::FromString(TEXT("Termal & Telsiz\n[3/N] Termal  |  [G] Merkez Telsiz")), SmallFont, FLinearColor::White);
			Canvas->DrawItem(M3);
			FCanvasTextItem Dial(FVector2D(MedX + CardW * 0.28f, ContentY + CardH - 42.0f), FText::FromString(TEXT("ACIL HAT : 112")), MedFont, FLinearColor(1.0f, 0.92f, 0.35f));
			Canvas->DrawItem(Dial);
		}

		if (PC && PC->WasInputKeyJustPressed(EKeys::Enter))
		{
			ActiveMenuTab = EMainMenuTab::ScenarioSelect;
		}
		return;
	}

	// ======================== 2. SENARYO SEÇİM EKRANI ========================
	if (ActiveMenuTab == EMainMenuTab::ScenarioSelect)
	{
		const TArray<TObjectPtr<UScenarioDataAsset>>& Scenarios = GI->RegisteredScenarios;
		if (Scenarios.Num() == 0) return;

		if (PC)
		{
			if (PC->WasInputKeyJustPressed(EKeys::One)) MenuSelectedIndex = 0;
			if (PC->WasInputKeyJustPressed(EKeys::Two)) MenuSelectedIndex = 1;
			if (PC->WasInputKeyJustPressed(EKeys::Three)) MenuSelectedIndex = 2;
			if (PC->WasInputKeyJustPressed(EKeys::Four)) MenuSelectedIndex = 3;
			if (PC->WasInputKeyJustPressed(EKeys::Five)) MenuSelectedIndex = 4;
			if (PC->WasInputKeyJustPressed(EKeys::Escape)) { ActiveMenuTab = EMainMenuTab::Home; return; }
		}
		MenuSelectedIndex = FMath::Clamp(MenuSelectedIndex, 0, Scenarios.Num() - 1);

		const float PadX = FMath::Max(36.0f, W * 0.035f);
		const float TopY = 30.0f;

		// Üst başlık + Geri butonu
		DrawBtn(PadX, TopY, 150.0f, 38.0f, TEXT("< ANA MENU"), FLinearColor(0.08f, 0.13f, 0.22f, 0.95f), FLinearColor(0.95f, 0.5f, 0.15f), [&]() {
			ActiveMenuTab = EMainMenuTab::Home;
		});

		FCanvasTextItem Hdr(FVector2D(PadX + 175.0f, TopY + 6.0f), FText::FromString(TEXT("OPERASYON SENARYOSU SECIN — 5 OZGUN HARITA")), LargeFont ? LargeFont : MedFont, FLinearColor(1.0f, 0.84f, 0.28f));
		Canvas->DrawItem(Hdr);

		// Sol: 5 Senaryo Kartı
		const float ListY = TopY + 58.0f;
		const float CardW = W * 0.44f;
		const float Gap = 10.0f;
		const float CardH = FMath::Clamp((H - ListY - 95.0f - Gap * 4.0f) / 5.0f, 76.0f, 118.0f);

		for (int32 i = 0; i < Scenarios.Num(); ++i)
		{
			UScenarioDataAsset* Sc = Scenarios[i];
			if (!Sc) continue;
			const float CY = ListY + i * (CardH + Gap);
			const bool bSel = (i == MenuSelectedIndex);
			const bool bHov = (MouseX >= PadX && MouseX <= PadX + CardW && MouseY >= CY && MouseY <= CY + CardH);
			if (bHov && bClick) MenuSelectedIndex = i;

			DrawRect(bSel ? FLinearColor(0.08f, 0.17f, 0.27f, 0.96f) : (bHov ? FLinearColor(0.05f, 0.10f, 0.17f, 0.94f) : FLinearColor(0.03f, 0.055f, 0.095f, 0.92f)), PadX, CY, CardW, CardH);
			DrawRect(Sc->AccentColor, PadX, CY, bSel ? 8.0f : 4.0f, CardH);
			if (bSel)
			{
				DrawRect(Sc->AccentColor, PadX, CY, CardW, 2.0f);
				DrawRect(Sc->AccentColor, PadX, CY + CardH - 2.0f, CardW, 2.0f);
			}

			const FString TitleStr = FString::Printf(TEXT("[%d]  %s"), i + 1, *Sc->ScenarioName.ToString());
			FCanvasTextItem T1(FVector2D(PadX + 18.0f, CY + 10.0f), FText::FromString(TitleStr), MedFont, bSel ? FLinearColor::White : FLinearColor(0.86f, 0.91f, 0.96f));
			Canvas->DrawItem(T1);

			FCanvasTextItem T2(FVector2D(PadX + 18.0f, CY + 36.0f), Sc->LocationSubtitle, SmallFont, FLinearColor(0.65f, 0.78f, 0.90f));
			Canvas->DrawItem(T2);

			const int32 BestSc = GI->GetBestScore(Sc->ScenarioId);
			const FString MetaLine = (BestSc > 0)
				? FString::Printf(TEXT("Sure: %.0f sn  |  En Iyi Skor: %d"), Sc->DefaultTimeLimitSeconds, BestSc)
				: FString::Printf(TEXT("Sure: %.0f sn  |  10 sn Giris Sinematigi"), Sc->DefaultTimeLimitSeconds);
			FCanvasTextItem T3(FVector2D(PadX + 18.0f, CY + 56.0f), FText::FromString(MetaLine), SmallFont, Sc->AccentColor);
			Canvas->DrawItem(T3);
		}

		// Sağ: Seçili Senaryo Detay + Görevler + Zorluk + Başlat
		UScenarioDataAsset* ActiveSc = Scenarios[MenuSelectedIndex];
		const float DetX = PadX + CardW + 24.0f;
		const float DetW = W - DetX - PadX;
		const float DetH = H - ListY - 95.0f;

		DrawRect(FLinearColor(0.03f, 0.058f, 0.105f, 0.95f), DetX, ListY, DetW, DetH);
		DrawRect(ActiveSc->AccentColor, DetX, ListY, DetW, 4.0f);

		FCanvasTextItem DT1(FVector2D(DetX + 22.0f, ListY + 18.0f), ActiveSc->ScenarioName, LargeFont ? LargeFont : MedFont, FLinearColor::White);
		Canvas->DrawItem(DT1);

		FCanvasTextItem DT2(FVector2D(DetX + 22.0f, ListY + 50.0f), ActiveSc->LocationSubtitle, SmallFont, ActiveSc->AccentColor);
		Canvas->DrawItem(DT2);

		float NY = DrawWrapped(ActiveSc->Description.ToString(), DetX + 22.0f, ListY + 82.0f, DetW - 44.0f, SmallFont, FLinearColor(0.88f, 0.93f, 0.98f), 20.0f);
		NY += 10.0f;

		FCanvasTextItem ObjHdr(FVector2D(DetX + 22.0f, NY), FText::FromString(TEXT("OPERASYON HEDEFLERI:")), SmallFont, FLinearColor(1.0f, 0.82f, 0.30f));
		Canvas->DrawItem(ObjHdr);
		NY += 22.0f;

		for (const FText& Obj : ActiveSc->ObjectiveList)
		{
			NY = DrawWrapped(TEXT("• ") + Obj.ToString(), DetX + 28.0f, NY, DetW - 56.0f, SmallFont, FLinearColor(0.82f, 0.94f, 0.88f), 19.0f);
		}

		NY += 10.0f;
		DrawRect(FLinearColor(0.05f, 0.13f, 0.09f, 0.92f), DetX + 20.0f, NY, DetW - 40.0f, 64.0f);
		DrawRect(FLinearColor(0.22f, 0.88f, 0.48f, 0.95f), DetX + 20.0f, NY, 3.0f, 64.0f);
		DrawWrapped(ActiveSc->TacticalHint.ToString(), DetX + 32.0f, NY + 8.0f, DetW - 64.0f, SmallFont, FLinearColor(0.58f, 1.0f, 0.72f), 19.0f);

		// Başlat Butonu (Alt Sağ — Kolay/Orta/Zor seçimi kaldırıldı, doğrudan tek tıkla başlar!)
		const float LaunchY = H - 72.0f;
		DrawBtn(DetX, LaunchY, DetW, 50.0f, FString::Printf(TEXT("OPERASYONU BASLAT  —  %s"), *ActiveSc->ScenarioName.ToString()),
			FLinearColor(0.08f, 0.54f, 0.24f, 0.98f), FLinearColor(0.32f, 1.0f, 0.55f), [&]() {
				bLaunchingScenario = true;
				LaunchFadeTimer = 0.0f;
				PendingLaunchScenario = ActiveSc;
				LoadingTipText = ActiveSc->TacticalHint.ToString();
			});

		if (PC && PC->WasInputKeyJustPressed(EKeys::Enter))
		{
			bLaunchingScenario = true;
			LaunchFadeTimer = 0.0f;
			PendingLaunchScenario = ActiveSc;
			LoadingTipText = ActiveSc->TacticalHint.ToString();
		}
		return;
	}

	// ======================== 3. AYARLAR EKRANI (GRAFİK / SES / KONTROLLER) ========================
	if (ActiveMenuTab == EMainMenuTab::Settings)
	{
		if (PC && PC->WasInputKeyJustPressed(EKeys::Escape)) { ActiveMenuTab = EMainMenuTab::Home; return; }

		const float PadX = FMath::Max(48.0f, W * 0.05f);
		const float TopY = 36.0f;

		DrawBtn(PadX, TopY, 150.0f, 38.0f, TEXT("< ANA MENU"), FLinearColor(0.08f, 0.13f, 0.22f, 0.95f), FLinearColor(0.95f, 0.5f, 0.15f), [&]() {
			ActiveMenuTab = EMainMenuTab::Home;
		});

		FCanvasTextItem Hdr(FVector2D(PadX + 175.0f, TopY + 6.0f), FText::FromString(TEXT("AYARLAR — GRAFIK, SES VE KONTROLLER")), LargeFont ? LargeFont : MedFont, FLinearColor(0.35f, 0.85f, 1.0f));
		Canvas->DrawItem(Hdr);

		float Y = TopY + 75.0f;
		// Grafik Kalitesi
		FCanvasTextItem GfxLbl(FVector2D(PadX, Y), FText::FromString(TEXT("GRAFIK KALITESI:")), MedFont, FLinearColor::White);
		Canvas->DrawItem(GfxLbl);
		const FString QNames[4] = { TEXT("DUSUK"), TEXT("ORTA"), TEXT("YUKSEK"), TEXT("EPIK") };
		for (int32 q = 0; q < 4; ++q)
		{
			const float QX = PadX + 260.0f + q * 130.0f;
			const bool bQSel = (GI->GraphicsQualityLevel == q);
			DrawBtn(QX, Y - 6.0f, 118.0f, 38.0f, QNames[q],
				bQSel ? FLinearColor(0.18f, 0.52f, 0.85f, 0.98f) : FLinearColor(0.06f, 0.11f, 0.18f, 0.95f),
				FLinearColor(0.35f, 0.85f, 1.0f), [&, q]() {
					GI->GraphicsQualityLevel = q;
					GI->ApplyUserSettings();
				});
		}

		// Ses Seviyesi
		Y += 72.0f;
		FCanvasTextItem VolLbl(FVector2D(PadX, Y), FText::FromString(FString::Printf(TEXT("ANA SES SEVIYESI: %%%.0f"), GI->MasterVolume * 100.0f)), MedFont, FLinearColor::White);
		Canvas->DrawItem(VolLbl);
		DrawBtn(PadX + 260.0f, Y - 6.0f, 110.0f, 38.0f, TEXT("-10%"), FLinearColor(0.14f, 0.18f, 0.26f, 0.95f), FLinearColor(1.0f, 0.5f, 0.2f), [&]() {
			GI->MasterVolume = FMath::Clamp(GI->MasterVolume - 0.1f, 0.0f, 1.0f);
			GI->ApplyUserSettings();
		});
		DrawBtn(PadX + 385.0f, Y - 6.0f, 110.0f, 38.0f, TEXT("+10%"), FLinearColor(0.14f, 0.18f, 0.26f, 0.95f), FLinearColor(0.25f, 0.95f, 0.5f), [&]() {
			GI->MasterVolume = FMath::Clamp(GI->MasterVolume + 0.1f, 0.0f, 1.0f);
			GI->ApplyUserSettings();
		});

		// Giriş Sinematiği
		Y += 72.0f;
		FCanvasTextItem CinLbl(FVector2D(PadX, Y), FText::FromString(TEXT("10 SN GIRIS SINEMATIGI:")), MedFont, FLinearColor::White);
		Canvas->DrawItem(CinLbl);
		DrawBtn(PadX + 260.0f, Y - 6.0f, 235.0f, 38.0f, GI->bPlayIntroCinematic ? TEXT("ACIK (10 sn)") : TEXT("KAPALI"),
			GI->bPlayIntroCinematic ? FLinearColor(0.10f, 0.45f, 0.25f, 0.95f) : FLinearColor(0.32f, 0.12f, 0.12f, 0.95f),
			FLinearColor(0.35f, 1.0f, 0.6f), [&]() {
				GI->bPlayIntroCinematic = !GI->bPlayIntroCinematic;
			});

		// Kontrol Rehberi
		Y += 86.0f;
		DrawRect(FLinearColor(0.03f, 0.06f, 0.11f, 0.92f), PadX, Y, FMath::Min(820.0f, W - PadX * 2.0f), 195.0f);
		DrawRect(FLinearColor(1.0f, 0.45f, 0.12f, 0.9f), PadX, Y, FMath::Min(820.0f, W - PadX * 2.0f), 3.0f);
		FCanvasTextItem CHdr(FVector2D(PadX + 20.0f, Y + 14.0f), FText::FromString(TEXT("KONTROL REHBERI")), MedFont, FLinearColor(1.0f, 0.84f, 0.28f));
		Canvas->DrawItem(CHdr);

		const TArray<FString> CtrlLines = {
			TEXT("W / A / S / D  : Hareket & Itfaiye Araci Surusu          |  Sol Tik : Su / Sondurucu Puskurtme"),
			TEXT("E              : Arac / Merdiven / Kesici / Sivil / Vana |  F       : Fener / Merdiven Tirman / Boru"),
			TEXT("1 / 2 / 3 / N  : Sondurucu / Balta / Termal Kamera       |  Ctrl    : Duman Altinda Egilme"),
			TEXT("G              : Telsiz Raporu   |  C : Arac Kamerasi    |  H       : Siren   |  TAB : Gorev Paneli"),
			TEXT("SPACE / ENTER  : Giris Sinematigini Atla                 |  R       : Yangin Tupu Doldur")
		};
		for (int32 c = 0; c < CtrlLines.Num(); ++c)
		{
			FCanvasTextItem CL(FVector2D(PadX + 20.0f, Y + 50.0f + c * 26.0f), FText::FromString(CtrlLines[c]), SmallFont, FLinearColor(0.86f, 0.92f, 0.98f));
			Canvas->DrawItem(CL);
		}
	}
}

void AFireSimulationHUD::DrawIntroCinematicOverlay(AFireMissionManager* Manager)
{
	if (!Canvas || !GetWorld()) return;

	UFont* LargeFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* MedFont = GEngine ? GEngine->GetMediumFont() : LargeFont;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : MedFont;
	if (!MedFont) return;

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	const float BarH = H * 0.11f;

	// Sinematik 21:9 letterbox siyah şeritler
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.96f), 0.0f, 0.0f, W, BarH);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.96f), 0.0f, H - BarH, W, BarH);

	AScenarioIntroDirector* Director = nullptr;
	for (TActorIterator<AScenarioIntroDirector> It(GetWorld()); It; ++It)
	{
		Director = *It;
		break;
	}

	const FString Title = Director ? Director->DisplayTitle : (Manager ? Manager->GetScenarioDisplayName() : TEXT("OPERASYON BASLIYOR"));
	const FString Sub = Director ? Director->DisplaySubtitle : TEXT("Olay Yeri Intikali");
	const float Elapsed = Director ? Director->ElapsedTime : 2.0f;
	const float Total = Director ? Director->DurationSeconds : 10.0f;

	// Yumuşak fade-in / fade-out başlık görünürlüğü
	float TextAlpha = 1.0f;
	if (Elapsed < 1.0f) TextAlpha = FMath::Clamp(Elapsed, 0.0f, 1.0f);
	else if (Elapsed > Total - 1.2f) TextAlpha = FMath::Clamp((Total - Elapsed) / 1.2f, 0.0f, 1.0f);

	const float PadX = 54.0f;
	const float TextY = H - BarH - 96.0f;
	DrawRect(FLinearColor(1.0f, 0.42f, 0.12f, TextAlpha), PadX, TextY, 5.0f, 68.0f);

	FCanvasTextItem T1(FVector2D(PadX + 18.0f, TextY + 4.0f), FText::FromString(Title.ToUpper()), LargeFont ? LargeFont : MedFont, FLinearColor(1.0f, 1.0f, 1.0f, TextAlpha));
	T1.Scale = FVector2D(1.35f, 1.35f);
	Canvas->DrawItem(T1);

	FCanvasTextItem T2(FVector2D(PadX + 18.0f, TextY + 42.0f), FText::FromString(Sub), MedFont, FLinearColor(1.0f, 0.72f, 0.25f, TextAlpha));
	Canvas->DrawItem(T2);

	// Sağ alt köşede atlama ipucu + süre çubuğu
	const FString SkipStr = TEXT("[SPACE / ENTER] SINEMATIGI ATLA");
	float TW = 0.0f, TH = 0.0f;
	Canvas->StrLen(SmallFont, SkipStr, TW, TH);
	FCanvasTextItem SkipTxt(FVector2D(W - TW - 44.0f, H - BarH * 0.5f - TH * 0.5f), FText::FromString(SkipStr), SmallFont, FLinearColor(0.85f, 0.90f, 0.96f, 0.85f));
	Canvas->DrawItem(SkipTxt);
}
