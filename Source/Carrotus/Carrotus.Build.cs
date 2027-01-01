using UnrealBuildTool;

public class Carrotus : ModuleRules
{
	public Carrotus(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Each file keeps its helpers in an anonymous namespace of its own.
		bUseUnity = false;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "CarrotusCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "ApplicationCore", "AudioExtensions", "HTTP", "InputCore", "InputDevice", "RenderCore", "Renderer", "RHI", "Slate", "SlateCore" });
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			// The system's own window to pick a folder in, and the controllers that XInput does not read.
			PublicSystemLibraries.AddRange(new[] { "shell32.lib", "ole32.lib", "hid.lib", "setupapi.lib" });
		}
	}
}
