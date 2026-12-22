// Copyright Epic Games, Inc. All Rights Reserved.

#include "FireHintSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void UFireHintSubsystem::Show(const UObject* WorldContext, int32 Key, float Duration, const FColor& Color, const FString& Text)
{
	if (!GEngine || !WorldContext)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
	if (!World)
	{
		return;
	}

	UFireHintSubsystem* Subsystem = World->GetSubsystem<UFireHintSubsystem>();
	if (!Subsystem)
	{
		return;
	}

	Subsystem->AddHint(Key, Duration, FLinearColor(Color), Text);
}

void UFireHintSubsystem::AddHint(int32 Key, float Duration, const FLinearColor& Color, const FString& Text)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	const double SafeDuration = static_cast<double>(FMath::Max(Duration, 0.35f));
	const double Expire = Now + SafeDuration;

	Hints.RemoveAll([Now](const FFireHintEntry& Entry)
	{
		return Entry.ExpireTime <= Now;
	});

	if (Key >= 0)
	{
		for (FFireHintEntry& Existing : Hints)
		{
			if (Existing.Key == Key)
			{
				Existing.Text = Text;
				Existing.Color = Color;
				Existing.ExpireTime = Expire;
				return;
			}
		}
	}

	FFireHintEntry NewEntry;
	NewEntry.Key = Key;
	NewEntry.Text = Text;
	NewEntry.Color = Color;
	NewEntry.StartTime = Now;
	NewEntry.ExpireTime = Expire;
	Hints.Add(MoveTemp(NewEntry));

	while (Hints.Num() > MaxHints)
	{
		Hints.RemoveAt(0);
	}
}

void UFireHintSubsystem::GetActiveHints(TArray<FFireHintEntry>& Out)
{
	Out.Reset();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	Hints.RemoveAll([Now](const FFireHintEntry& Entry)
	{
		return Entry.ExpireTime <= Now;
	});

	Out = Hints;
}
