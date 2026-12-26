using UnrealBuildTool;
using System.Collections.Generic;

public class classWork2Target : TargetRules
{
	public classWork2Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V4;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_3;
		ExtraModuleNames.Add("classWork2");
	}
}
