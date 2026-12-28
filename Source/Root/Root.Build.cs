using UnrealBuildTool;

public class Root : ModuleRules
{
	public Root(ReadOnlyTargetRules Target) : base(Target)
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
			"UMG"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule",
			"ImageCore",
			"NavigationSystem",
			"Slate",
			"SlateCore"
		});
	}
}
