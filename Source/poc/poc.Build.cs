// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class poc : ModuleRules
{
	public poc(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG", "Slate", "SlateCore", "ApplicationCore" });

		PrivateDependencyModuleNames.AddRange(new string[] {  });

	}
}
