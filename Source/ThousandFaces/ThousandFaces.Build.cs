// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ThousandFaces : ModuleRules
{
	public ThousandFaces(ReadOnlyTargetRules Target) : base(Target)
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
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"ThousandFaces",
			"ThousandFaces/Variant_Platforming",
			"ThousandFaces/Variant_Platforming/Animation",
			"ThousandFaces/Variant_Combat",
			"ThousandFaces/Variant_Combat/AI",
			"ThousandFaces/Variant_Combat/Animation",
			"ThousandFaces/Variant_Combat/Gameplay",
			"ThousandFaces/Variant_Combat/Interfaces",
			"ThousandFaces/Variant_Combat/UI",
			"ThousandFaces/Variant_SideScrolling",
			"ThousandFaces/Variant_SideScrolling/AI",
			"ThousandFaces/Variant_SideScrolling/Gameplay",
			"ThousandFaces/Variant_SideScrolling/Interfaces",
			"ThousandFaces/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
