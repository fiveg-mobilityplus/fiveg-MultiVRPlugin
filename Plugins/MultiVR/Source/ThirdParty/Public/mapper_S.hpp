// mapper_S.hpp - 更新版本

#ifndef MAPPER_S_HPP
#define MAPPER_S_HPP
// ⚠ PLATFORM_ANDROID 是引擎在 HAL/Platform.h 裡定義的，必須先 include 才能用。
//   直接寫 #if PLATFORM_ANDROID && WITH_MARKERLESS 會被當成未定義、以 0 取代，一般 build 只是警告，
//   但打包外掛會把 C4668 當成錯誤。
#include "HAL/Platform.h"

// markerless(RTAB-Map/PCL/Boost)是選配。使用者沒安裝那包依賴時
// ThirdParty.Build.cs 會把 WITH_MARKERLESS 設為 0,整個檔案編譯掉。
#ifndef WITH_MARKERLESS
#define WITH_MARKERLESS 0
#endif


#if PLATFORM_ANDROID // Start platform guard

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif



// ========== 啟動/停止 ==========
bool mapperS_start(const char* yamlPath, const char* dbPath);
void mapperS_stop();

// ========== 影像輸入 ==========
void mapperS_push_left(const uint8_t* data, int width, int height, int strideBytes, int64_t tsNanos);
void mapperS_push_right(const uint8_t* data, int width, int height, int strideBytes, int64_t tsNanos);

// ========== SLAM 執行 ==========
bool mapperS_step();

// ========== 查詢 ==========
int mapperS_getLastNodeId();
bool mapperS_getPose6(float out6[6]);
void mapperS_getLastPose(float outPose16[16]);

// ========== 路徑操作 ==========
int mapperS_copyPathXZ(float* outArray, int maxPoints);
int mapperS_getPathSize();
void mapperS_clearPath();

// ========== 流模式 ==========
int mapperS_getFlowMode();

// ========== Log 控制 ==========
// level: 0=QUIET(純定位), 1=NORMAL(一般), 2=VERBOSE(建圖/除錯)
void mapperS_setLogLevel(int level);
int mapperS_getLogLevel();

// ========== 離線測試 ==========
bool mapperS_testLocalization(const char* leftPath, const char* rightPath);

#ifdef __cplusplus
}
#endif

#endif // PLATFORM_ANDROID // End platform guard

#endif // MAPPER_S_HPP