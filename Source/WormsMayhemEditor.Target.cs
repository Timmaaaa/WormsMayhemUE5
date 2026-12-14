using UnrealBuildTool;
using System.Collections.Generic;

public class WormsMayhemEditorTarget : TargetRules
{
	public WormsMayhemEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("WormsMayhem");
	}
}