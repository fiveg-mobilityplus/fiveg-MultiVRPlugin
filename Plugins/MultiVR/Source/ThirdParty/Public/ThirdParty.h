// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

// 插件 log 等級(藍圖節點 MultiVRGIS::ApplyPerfSettings 設定):
//   0 = 全關   1 = 重要(連線、地圖、定位結果、離群、巡檢 SURVEY、錯誤)
//   2 = 全部(再加每秒/每幀的效能診斷:[STEREORESULT] [SLAMPERF] [STEREOPERF] [STEREO] [STEREOINPUT])
// 預設 2 = 跟原本一樣。關閉時連字串都不組。
extern THIRDPARTY_API int32 GMultiVRLogLevel;
#define MVR_LOG(...)   do { if (GMultiVRLogLevel >= 1) { UE_LOG(__VA_ARGS__); } } while (0)
#define MVR_LOG_V(...) do { if (GMultiVRLogLevel >= 2) { UE_LOG(__VA_ARGS__); } } while (0)

class FThirdPartyModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
