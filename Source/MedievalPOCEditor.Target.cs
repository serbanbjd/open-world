using UnrealBuildTool;

public class MedievalPOCEditorTarget : TargetRules
{
	public MedievalPOCEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("MedievalPOC");
	}
}
