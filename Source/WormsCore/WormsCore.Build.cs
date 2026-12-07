using UnrealBuildTool;

public class WormsCore : ModuleRules
{
	public WormsCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.AddRange(new string[] { "WormsCore/Public" });

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"GameplayTags",
			"GeometryCore",
			"GeometryFramework",
			"DynamicMesh"
		});

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"EnhancedInput"
		});
	}
}