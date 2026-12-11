using UnrealBuildTool;

public class MedievalPOCTarget : TargetRules
{
	public MedievalPOCTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("MedievalPOC");
	}
}
