using UnrealBuildTool;

public class DrawLotsEditor : ModuleRules
{
	public DrawLotsEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "DrawLots",
			"Slate", "SlateCore", "PropertyEditor", "UnrealEd", "AssetTools"
		});
	}
}
