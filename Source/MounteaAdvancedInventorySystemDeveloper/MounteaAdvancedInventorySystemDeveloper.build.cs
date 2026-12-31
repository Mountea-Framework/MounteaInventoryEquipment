using UnrealBuildTool;
 
public class MounteaAdvancedInventorySystemDeveloper : ModuleRules
{
	public MounteaAdvancedInventorySystemDeveloper(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"DeveloperSettings", 
				"InputCore"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Projects",
				"Engine",
				"Slate",
				"SlateCore",
				"GameplayTags",
				
				"MounteaAdvancedInventorySystem"
			}
		);

		if (Target.bBuildEditor == true) 
		{
			PrivateDependencyModuleNames.AddRange(
				new string[]
				{
					"EditorStyle",
					"BlueprintGraph",
					"ApplicationCore",
					"UnrealEd",
					"GraphEditor",
					"KismetCompiler",
					"PropertyEditor",
					"ToolMenus",
					"AssetTools",
					"ContentBrowser"
				}
			);
		}
	}
}