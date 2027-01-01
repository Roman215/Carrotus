using UnrealBuildTool;

public class CarrotusTarget : TargetRules
{
	public CarrotusTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Carrotus");

		if (Target.Configuration == UnrealTargetConfiguration.Shipping)
		{
			// The player's builds keep their log, so a report can tell what happened.
			BuildEnvironment = TargetBuildEnvironment.Unique;
			bUseLoggingInShipping = true;
			// A single-player game without navigation: neither the engine's server code nor its navigation meshes.
			bWithServerCode = false;
			bCompileRecast = false;
			if (Target.Platform == UnrealTargetPlatform.Win64)
			{
				// The engine's logs and crash reports go where PlayerFolders.cpp keeps the settings and saves.
				GlobalDefinitions.Add("UE_SAVED_DIR_OVERRIDE=Romasters/Carrotus");
			}
		}
	}
}
