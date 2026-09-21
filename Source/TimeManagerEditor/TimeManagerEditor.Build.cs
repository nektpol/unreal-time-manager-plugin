// Copyright Neko Creative Technologies. All Rights Reserved.

using UnrealBuildTool;

public class TimeManagerEditor : ModuleRules
{
	public TimeManagerEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"TimeManager",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AssetRegistry",
			"CoreUObject",
			"Engine",
			"PropertyEditor",
			"Slate",
			"SlateCore",
			"UnrealEd",
			"ToolMenus",
			"WorkspaceMenuStructure",
			"InputCore",
			"DeveloperSettings",
		});
	}
}

