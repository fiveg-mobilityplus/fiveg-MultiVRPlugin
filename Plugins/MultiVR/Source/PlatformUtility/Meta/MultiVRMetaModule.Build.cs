// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;


public class MultiVRMetaModule : ModuleRules
{
	public MultiVRMetaModule(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		// 同 MultiVR.Build.cs:Server 用共用 PCH 會寫死本機引擎路徑 → 客戶端 LNK2011
		if (Target.Type == TargetType.Server) PCHUsage = ModuleRules.PCHUsageMode.NoPCHs;

		PublicIncludePaths.AddRange(
			new string[] {
				// ... add public include paths required here ...

			}
			);

		if (Target.Platform == UnrealTargetPlatform.Android)
		{

	
		}
				
		
		PrivateIncludePaths.AddRange(
			new string[] {
				// ... add other private include paths required here ...
			}
			);
			
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"HTTP",
				// ... add other public dependencies that you statically link with here ...
				"OculusXRPassthrough",
				"OculusXRHMD",
				"OculusXRMovement",
			}
			);
			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				// ... add private dependencies that you statically link with here ...	

				"RHI",
				"RenderCore",

			}
			);
		
		
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);









	}
}
