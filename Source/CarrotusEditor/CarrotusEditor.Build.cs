using System.IO;
using UnrealBuildTool;

/// <summary>Editor-only code: headless tools that exercise the game without a window. Never shipped.</summary>
public class CarrotusEditor : ModuleRules
{
	public CarrotusEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Each file keeps its helpers in an anonymous namespace of its own.
		bUseUnity = false;
		PrivateDependencyModuleNames.AddRange(new[] { "ApplicationCore", "Core", "CoreUObject", "Engine", "InputCore", "Carrotus", "CarrotusCore", "RenderCore", "RHI", "Slate", "SlateCore", "UnrealEd" });
		// What the core's own tests make up, for its tests in the engine.
		PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "../../Tests"));
	}
}
