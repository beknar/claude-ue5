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
		// (the list of 2026-12-09, PR 5: the clutter's run-time PCG back-end (RDClutterPcg26.cpp) and the piles' json (RDClutter26.cpp))
		PublicDependencyModuleNames.AddRange(new string[] { "PCG", "Json", "PhysicsCore" });
		// (the list of 2026-12-28, PR 3: a table's own faces asked where a thing lies (RD/RDList34b.cpp))
		PrivateDependencyModuleNames.Add("Chaos");
		// (the user's of 2026-12-13: the drawn view's size read in a post-process callback (RD/RDSquareDynRes.cpp))
		PrivateDependencyModuleNames.Add("Renderer");
		// (the list of 2026-12-26: the recorder (RD/RDList33c.cpp): Windows' Media Foundation, loaded only when it is first called)
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.AddRange(new string[] { "mfplat.lib", "mfreadwrite.lib", "mfuuid.lib", "mf.lib" });
			PublicDelayLoadDLLs.AddRange(new string[] { "mfplat.dll", "mfreadwrite.dll" });
		}
		// (the user's of 2026-12-28: the headless fights' Linux game: clang calls a local named as a member, or code never reached, an error, which Windows' compiler never did)
		if (Target.Platform == UnrealTargetPlatform.Linux) { CppCompileWarningSettings.ShadowVariableWarningLevel = WarningLevel.Off; CppCompileWarningSettings.UnreachableCodeWarningLevel = WarningLevel.Off; }
		// (tests in the editor: play in a window of its own (RD/RDEditorPlay.cpp); never in a game)
		if (Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "MeshDescription", "SkeletalMeshDescription", "AnimationCore" });
	}
}
