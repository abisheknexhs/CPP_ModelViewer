// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class CPP_ModelViewer : ModuleRules
{
    public CPP_ModelViewer(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "UMG",           // Required for UUserWidget
            "Slate",         // Required for UI framework
            "SlateCore"      // Required for core UI types
        });

        PrivateDependencyModuleNames.AddRange(new string[] { });
    }
}