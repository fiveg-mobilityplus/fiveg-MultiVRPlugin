using UnrealBuildTool;
using System.IO;
using System;

public class ThirdParty : ModuleRules
{
    public ThirdParty(ReadOnlyTargetRules Target) : base(Target)
    {
        bUsePrecompiled = true;
        // 內附的 Eigen 3.3.5 在 Meta.h:290 用了 std::result_of —— C++17 棄用、C++20 移除。
        // UE 5.7 的 BuildSettingsVersion.V6 預設 C++20,且已「不再支援 C++17」
        // (CppStandardVersion.Cpp17 標為 obsolete,UBT 會直接擋下),所以不能靠降標準迴避。
        // Eigen 自己有開關:Macros.h:391 是 #ifndef EIGEN_HAS_STD_RESULT_OF,
        // 定義成 0 它就改走內建的 SFINAE 路徑(unary_result_of_select),不碰 std::result_of。
        // 對 5.3(C++17)同樣有效,所以兩條分支可以共用這份檔案。
        PublicDefinitions.Add("EIGEN_HAS_STD_RESULT_OF=0");

        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
        // 預編譯交付:Server(MSVC)物件檔用共用 PCH 會寫死本機引擎的 PCH 路徑,
        // 客戶引擎裝在別的路徑就 LNK2011。Server 不用 PCH,物件檔才可攜。
        if (Target.Type == TargetType.Server) PCHUsage = ModuleRules.PCHUsageMode.NoPCHs;
        
        PublicIncludePaths.AddRange(
            new string[] {
                // ... add public include paths required here ...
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
                "HTTP",
                // ... add other public dependencies that you statically link with here ...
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

        // ==========================================
        // Android Platform Configuration
        // ==========================================
        if (Target.Platform == UnrealTargetPlatform.Android)
        {
            // -------------------------------------------------------------------------
            // [關鍵修正] 1. 路徑變數定義移至最上方，避免 CS0841 錯誤
            // [關鍵修正] 2. 使用雙反斜線 "\\" 避免字串轉義錯誤
            // -------------------------------------------------------------------------
            string rootLibPath = Path.Combine(ModuleDirectory, "../../Library");
            // ⚠ 用 Path.GetFullPath 把 "../.." 化掉並統一分隔符。
            //   舊寫法 .Replace("\\","/") 只改到前半段，後面的 Path.Combine 在 Windows 又接回反斜線，
            //   結果變成 ".../Library/Android\libs/arm64-v8a" 這種混用的路徑，UBT 解不開：
            //   Library '...libomp.a' was not resolvable to a file ... This is slow and
            //   dependency checking will not work for it.
            string androidSpecificLibPath = Path.GetFullPath(Path.Combine(ModuleDirectory, "../../Library/Android"));
            string androidArm64LibPath = Path.Combine(androidSpecificLibPath, "libs", "arm64-v8a");

            PublicDefinitions.Add("ISANDROID=1");
            // Define static macros to avoid __declspec(dllimport) errors from Windows-generated headers
            PublicDefinitions.Add("UTILITE_STATIC_DEFINE");
            PublicDefinitions.Add("RTABMAP_CORE_STATIC_DEFINE");
            
            bEnableExceptions = true;
            bUseRTTI = true; // Enabled for typeid usage in OpenCV

            // --- Include Paths ---
            // Relative paths from Plugins/MultiVR/Source/ThirdParty
            // ⚠ 第三方標頭一律走 PublicSystemIncludePaths(等同 -isystem),不要用 PublicIncludePaths。
            //   理由:打包外掛(RunUAT BuildPlugin)會開 -Werror,而這些函式庫內部本來就有警告。
            //   實例:引擎 AutoRTFM.h 的 #include <memory.h> 會被下面的 pcl 路徑劫持成 pcl/memory.h,
            //   它再 #include <Eigen/Core>,最後在 Eigen/src/Core/util/Memory.h(73) 的
            //   ::operator new(huge); 觸發 -Wunused-result → 打包時變成 error。
            //   一般專案 build 沒開 -Werror 所以只是警告,打包才會爆。
            //   改成系統標頭路徑後,編譯器不會對這些標頭「內部」發警告,自己的程式碼照樣受檢查。
            string rootIncludePath = Path.Combine(ModuleDirectory , "../../Include/Android/include");
            // ===== markerless 依賴是「選配」=====
            // 那一整包標頭 + 函式庫約 3.2 GB(libpcl_features.a 一個就 985 MB),
            // 不隨外掛交付。使用者要用 markerless 才另外把 markerless 依賴包解壓到
            //     Plugins/MultiVR/Include/Android/include 與 Plugins/MultiVR/Library/Android/libs/arm64-v8a。
            // 這裡用依賴包的核心函式庫在不在當判斷,有才加那些 include/lib 並開 WITH_MARKERLESS=1。
            // 沒有的話整個 markerless 路徑會被編譯掉,只剩 ArUco 定位,build 照樣過。
            bool bHasMarkerless = File.Exists(Path.Combine(androidArm64LibPath, "librtabmap_core.a"));
            PublicDefinitions.Add("WITH_MARKERLESS=" + (bHasMarkerless ? "1" : "0"));
            Console.WriteLine("--- [MultiVR] markerless deps " + (bHasMarkerless ? "FOUND" : "NOT found")
                              + ". WITH_MARKERLESS=" + (bHasMarkerless ? "1" : "0") + " ---");

            PublicSystemIncludePaths.Add(rootIncludePath); // Generic Android Includes
            if (bHasMarkerless)
            {
                PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "rtabmap/corelib/include"));
                PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "rtabmap/utilite/include"));
                PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "rtabmap/build/corelib/src/include")); // Generated export headers
                PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "rtabmap/build/utilite/src/include")); // Generated export headers
            }
            PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "aruco"));
            PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "3rdparty/eigen3"));
            PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "tests"));
            if (bHasMarkerless)
            {
                PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "pcl"));
                PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "boost"));
            }
            PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "opencv2")); // Headers for vcpkg OpenCV
            PublicSystemIncludePaths.Add(Path.Combine(rootIncludePath, "opencv2/flann")); // More specific OpenCV headers
            // 原本這裡還有一行把 "opencv2/opencv.hpp" 當成「目錄」加進來 —— 那是檔案不是目錄,
            // UBT 會warn「Referenced directory ... does not exist」,而且沒有任何作用,已移除。


            // --- Link Libraries ---
            
            // Libraries (path: Library/Android/libs/arm64-v8a)

            // ---------------------------------------------------------------
            // [關鍵修正] OpenMP Library: 防止 UnsatisfiedLinkError 崩潰
            // ---------------------------------------------------------------
            
            // 1. 加入 .a (靜態庫) 給編譯器 Linker 使用，解決 undefined symbol
            PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libomp.a"));

            // 2. 加入 .so (動態庫) 給 Runtime 使用
            string LibOmpSo = Path.Combine(androidArm64LibPath, "libomp.so");
            
            // 讓 UBT 知道這裡有個 .so
            PublicAdditionalLibraries.Add(LibOmpSo); 
            
            // [最重要] 強制將 .so 複製打包進 APK 的 lib/arm64 資料夾，解決手機閃退
            RuntimeDependencies.Add(LibOmpSo); 
            // ---------------------------------------------------------------
            
            // Original OpenCV Libraries (Original compatible ones, from Android/libs subfolder)
            string[] OpenCVLibs = {
                "libopencv_core.a", "libopencv_imgproc.a", "libopencv_objdetect.a",
                "libopencv_flann.a", "libopencv_features2d.a", "libopencv_calib3d.a",
                "libopencv_aruco.a","libopencv_imgcodecs.a","libopencv_video.a","libopencv_videoio.a",
                "libopencv_photo.a" // Added for createMergeMertens
            };
            foreach (string lib in OpenCVLibs)
            {
                // 使用 androidArm64LibPath 確保指向 libs/arm64-v8a
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, lib));
            }

            // Other 3rd Party Libraries (Original compatible ones, from Android/3rdparty/libs subfolder)
            string[] ThirdPartyLibs = {
                "libcpufeatures.a","libittnotify.a","liblibopenjp2.a","libtegra_hal.a","liblibwebp.a"
                ,"liblibtiff.a","liblibpng.a","libIlmImf.a",
                "liblibjpeg-turbo.a" // Restored to provide jpeg_default_qtables
            };
            foreach (string lib in ThirdPartyLibs)
            {
                // Note: Assuming these are in Android/3rdparty/libs/arm64-v8a based on your previous path logic
                PublicAdditionalLibraries.Add(Path.Combine(androidSpecificLibPath, "3rdparty/libs/arm64-v8a", lib));
            }
            PublicAdditionalLibraries.Add(Path.Combine(androidSpecificLibPath, "libMylibs.a")); // If this is a custom lib, keep it

            // ⚠ 這一段的位置很重要,不要往上搬。
            //   libjpeg.a(vcpkg 的 libjpeg-turbo)與 3rdparty 的 liblibjpeg-turbo.a(OpenCV 內建)
            //   定義同一組 jpeg_* 符號。靜態庫只在需要解析未定義符號時才拉出目的檔,
            //   libjpeg.a 排在最後就不會被拉到;一旦搬到 OpenCV 之前,兩個都會被拉出來 →
            //   ld.lld: error: duplicate symbol: jpeg_add_quant_table / jpeg_set_defaults / ...

            // ===== markerless 專屬函式庫 =====
            // 共 61 個(含 g2o 7 個)、約 3.2 GB。使用者沒安裝 markerless 選配包時整段跳過,
            // 連結不會因為找不到檔案而失敗。
            if (bHasMarkerless)
            {
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "librtabmap_core.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "librtabmap_utilite.a"));
                // g2o(BSD,只用 Eigen;沒有 csparse/cholmod):圖最佳化
                foreach (string g2oLib in new string[] {
                    "libg2o_core.a", "libg2o_stuff.a", "libg2o_types_slam2d.a", "libg2o_types_slam3d.a",
                    "libg2o_types_sba.a", "libg2o_solver_eigen.a", "libg2o_solver_pcg.a" })
                {
                    PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, g2oLib));
                }
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_atomic.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_chrono.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_container.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_context.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_date_time.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_filesystem.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_graph.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_iostreams.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_program_options.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_random.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_serialization.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_system.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_thread.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libboost_wserialization.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libflann_cpp_s.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libflann_s.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_common.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_features.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_filters.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_io_ply.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_io.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_kdtree.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_keypoints.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_ml.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_octree.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_recognition.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_registration.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_sample_consensus.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_search.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_segmentation.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_stereo.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_surface.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpcl_tracking.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libbz2.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libjpeg.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "liblz4.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "liblzma.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpng.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libpng16.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libqhullcpp.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libqhullstatic_r.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libqhullstatic.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libquirc.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libsharpyuv.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libtiff.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libturbojpeg.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libwebp.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libwebpdecoder.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libwebpdemux.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libwebpmux.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libz.a"));
                PublicAdditionalLibraries.Add(Path.Combine(androidArm64LibPath, "libzstd.a"));
            }


            // -------------------------------------------------------------------------
            // [關鍵修正] PCL, Boost, Flann 全部指向 androidArm64LibPath (不再用 rootLibPath)
            // -------------------------------------------------------------------------


			// ---------------------------------------------------------
			// [新增] 註冊 APL XML 檔案
			// ---------------------------------------------------------
			string AplPath = Path.Combine(ModuleDirectory, "ThirdParty_APL.xml");
			
			// 確保檔案真的存在，避免路徑錯誤
			if (File.Exists(AplPath))
			{
				AdditionalPropertiesForReceipt.Add("AndroidPlugin", AplPath);
				Console.WriteLine("APL Path added: " + AplPath);
			}
			else
			{
				Console.WriteLine("Error: APL File not found at: " + AplPath);
			}
        }
        else
        {
            PublicDefinitions.Add("ISANDROID=0");

            // Add Windows Include Paths
            // 同上:第三方標頭一律 PublicSystemIncludePaths,打包外掛時的 -Werror 才不會被
            // 函式庫內部的警告炸掉(Windows 編輯器版也是打包流程的一環)。
            // Prioritize Win64 specific headers (e.g. OpenCV for Windows)
            PublicSystemIncludePaths.Add(Path.Combine(ModuleDirectory, "../../Include/Win64/include"));
            
            // Fallback to Android headers for libraries that might share headers (if missing in Win64)
            // Ensure Win64 path is added BEFORE this to avoid platform conflicts for OpenCV etc.
            PublicSystemIncludePaths.Add(Path.Combine(ModuleDirectory, "../../Include/Android/include"));
            PublicSystemIncludePaths.Add(Path.Combine(ModuleDirectory, "../../Include/Android/include/aruco"));
            PublicSystemIncludePaths.Add(Path.Combine(ModuleDirectory, "../../Include/Android/include/3rdparty/eigen3"));
        }
    }
}