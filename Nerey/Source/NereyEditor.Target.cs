using UnrealBuildTool;

public class NereyEditorTarget : TargetRules
{
	public NereyEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		// Unreal 5.9 не поддържа MSVC 14.51, а на компютъра има и 14.52.
		WindowsPlatform.CompilerVersion = "14.50.35717";
		ExtraModuleNames.Add("Nerey");
	}
}
