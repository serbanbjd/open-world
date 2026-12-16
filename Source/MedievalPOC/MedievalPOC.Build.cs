using UnrealBuildTool;

public class MedievalPOC : ModuleRules
{
	public MedievalPOC(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"ProceduralMeshComponent",
			"AIModule",
			"NavigationSystem",
			"RenderCore",
			"RHI"
		});
	}
}
