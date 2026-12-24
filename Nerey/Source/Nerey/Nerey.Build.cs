using UnrealBuildTool;

public class Nerey : ModuleRules
{
	public Nerey(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG", "Slate", "SlateCore", "DeveloperSettings", "AudioMixer"
		});
		PublicIncludePaths.Add("Nerey");
	}
}
