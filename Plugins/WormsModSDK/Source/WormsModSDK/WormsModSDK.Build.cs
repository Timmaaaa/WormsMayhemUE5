using UnrealBuildTool;

public class WormsModSDK : ModuleRules
{
	public WormsModSDK(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"WormsCore",
			"PakFile",
			"Json",
			"JsonUtilities",
			"AssetRegistry"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}