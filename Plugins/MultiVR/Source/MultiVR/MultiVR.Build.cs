// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;
using System.Linq;

public class MultiVR : ModuleRules
{
	public MultiVR(ReadOnlyTargetRules Target) : base(Target)
	{
        bUsePrecompiled = true;
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		// 預編譯交付:Server(MSVC)物件檔用共用 PCH 會寫死本機引擎的 PCH 路徑,
		// 客戶引擎裝在別的路徑就 LNK2011。Server 不用 PCH,物件檔才可攜。
		if (Target.Type == TargetType.Server) PCHUsage = ModuleRules.PCHUsageMode.NoPCHs;


		
		
		PublicIncludePaths.AddRange(
			new string[] {
				// ... add public include paths required here ...
				//Path.Combine(ModuleDirectory, "cpp/3rdparty/asio/asio/include"),
				//Path.Combine(ModuleDirectory, "cpp/aruco/aruco/dcf"),
				//Path.Combine(ModuleDirectory, "cpp/aruco/aruco"),
				//Path.Combine(ModuleDirectory, "cpp/3rdparty/websocketpp"),
				//Path.Combine(ModuleDirectory, "native/jni/include")


				//Path.Combine(ModuleDirectory, "../MetaXR/Source/OculusXRHMD/Public"),
				//Path.Combine(ModuleDirectory, "../MetaXR/Source/OculusXRPassthrough/Public")
				
			}
			);
				
		
		PrivateIncludePaths.AddRange(
			new string[] {
				// ... add other private include paths required here ...
			}
			);
			
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"WebSockets",
				"HTTP",
				"Networking",
				"Sockets",
				// ... add other public dependencies that you statically link with here ...
			}
			);
			
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
				"Json",
				"JsonUtilities",
				"AndroidPermission",
				"RHI",
                		"RenderCore",
				"ThirdParty",
				"HeadMountedDisplay",
				"XRBase",
				"EyeTracker",

				// ... add private dependencies that you statically link with here ...	
			}
			);
		


		
    




		
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);

			if (Target.Platform == UnrealTargetPlatform.Android)
			{

				PrivateDependencyModuleNames.Add("Launch");
				// AndroidPlugin
				{
					string PluginPath = Utils.MakePathRelativeTo(ModuleDirectory, Target.RelativeEnginePath);
					AdditionalPropertiesForReceipt.Add("AndroidPlugin", Path.Combine(PluginPath, "Android/MultiVRManifest_APL.xml"));
				}
			}






			// 在 UE 5.3 中，透過 Target.ProjectDefinitions 或過濾所有插件來檢查
       	var ProjectDescriptor = UnrealBuildTool.ProjectDescriptor.FromFile(Target.ProjectFile);
		bool bMetaPluginEnable = false;

		// 尋找 MetaXR 插件是否在列表中且被設為 Enabled
		var MetaXRPlugin = ProjectDescriptor.Plugins.FirstOrDefault(p => p.Name == "OculusXR");
		if (MetaXRPlugin != null && MetaXRPlugin.bEnabled)
		{
			bMetaPluginEnable = true;
			
		}

	
        if (bMetaPluginEnable)
        {

            // 1. 加入依賴（注意：5.3 之後模組名稱通常是 MetaXR開頭）
            PrivateDependencyModuleNames.AddRange(
                new string[] {
				"MultiVRMetaModule",
                }
            );
            
            // 2. 定義宏
            PublicDefinitions.Add("WITH_META_XR=1");
            System.Console.WriteLine("--- [MultiVR] MetaXR Plugin detected! WITH_META_XR=1 ---");
        }
        else
        {
            PublicDefinitions.Add("WITH_META_XR=0");
            System.Console.WriteLine("--- [MultiVR] MetaXR Plugin NOT found. WITH_META_XR=0 ---");
        }












	}
}
