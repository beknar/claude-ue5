using UnrealBuildTool;

public class claude_ue5 : ModuleRules
{
	public claude_ue5(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Niagara", "EnhancedInput", "RenderCore", "RHI", "AudioMixer", "SlateCore", "Slate", "HairStrandsCore", "ImageCore", "MoviePlayer" });
		// (UE 5.9: Cascade's runtime moved out of Engine into the Cascade plugin's CascadeRuntime module, the uproject's Cascade entry)
		PublicDependencyModuleNames.Add("CascadeRuntime");
		// (the list of 2026-11-30: the screen's own size, FDisplayMetrics (RD/RDDisplay20.cpp))
		PublicDependencyModuleNames.Add("ApplicationCore");
		// (the list of 2026-12-07, PR 2: the NPC bodies under the animation budget (RD/RDList25b.h: USkeletalMeshComponentBudgeted))
		PublicDependencyModuleNames.Add("AnimationBudgetAllocator");
		// (the list of 2026-12-07, PR 3: ticks by the significance manager (RD/RDList25c.cpp))
		PublicDependencyModuleNames.Add("SignificanceManager");
		// (tests in the editor: play in a window of its own (RD/RDEditorPlay.cpp); never in a game)
		if (Target.bBuildEditor) PrivateDependencyModuleNames.Add("UnrealEd");
	}
}
