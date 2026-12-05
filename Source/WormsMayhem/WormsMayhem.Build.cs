using UnrealBuildTool;

public class WormsMayhem : ModuleRules
{
	public WormsMayhem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"WormsCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		// Uncomment if you are not using Unreal Editor:
		// bOverrideBuildEnvironment = true;
	}
}