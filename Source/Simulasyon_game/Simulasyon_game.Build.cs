// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Simulasyon_game : ModuleRules
{
	public Simulasyon_game(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore",
			"RenderCore",
			"Niagara",
			"CableComponent",
			"MovieSceneCapture",
			"MovieScene",
			"MovieSceneTracks",
			"LevelSequence",
			"AudioMixer"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Simulasyon_game",
			"Simulasyon_game/Scenarios",
			"Simulasyon_game/Variant_Platforming",
			"Simulasyon_game/Variant_Platforming/Animation",
			"Simulasyon_game/Variant_Combat",
			"Simulasyon_game/Variant_Combat/AI",
			"Simulasyon_game/Variant_Combat/Animation",
			"Simulasyon_game/Variant_Combat/Gameplay",
			"Simulasyon_game/Variant_Combat/Interfaces",
			"Simulasyon_game/Variant_Combat/UI",
			"Simulasyon_game/Variant_SideScrolling",
			"Simulasyon_game/Variant_SideScrolling/AI",
			"Simulasyon_game/Variant_SideScrolling/Gameplay",
			"Simulasyon_game/Variant_SideScrolling/Interfaces",
			"Simulasyon_game/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
