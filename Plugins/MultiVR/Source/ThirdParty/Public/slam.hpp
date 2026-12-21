// ⚠ PLATFORM_ANDROID 是引擎在 HAL/Platform.h 裡定義的，必須先 include 才能用。
//   直接在第一行寫 #if PLATFORM_ANDROID，它會被當成未定義、以 0 取代，
//   一般 build 只是警告，但打包外掛會把 C4668 當成錯誤：
//   error C4668: 'PLATFORM_ANDROID' 未定義為前置處理器巨集，以 '0' 取代
#include "HAL/Platform.h"

#if PLATFORM_ANDROID


#pragma once

#include "CoreMinimal.h"
#include <opencv2/core.hpp>
#include <opencv2/video/tracking.hpp>  // ✅ for KalmanFilter
#include <aruco/cameraparameters.h>
#include <map>
#include <functional>

typedef std::function<void(const std::string&)> SlamResultCallback;

void setSlamResultCallback(SlamResultCallback callback);

extern SlamResultCallback g_callback;

struct MarkerPose {
    int id;
    cv::Vec3d tvec;
    cv::Vec3d rvec;
};

// ✅ 加入完整 KalmanFilter3D 定義
class KalmanFilter3D {
public:
    KalmanFilter3D(double dt = 1.0 / 30.0) : dt(dt) {
        kf.init(6, 3, 0, CV_64F);
        state = cv::Mat::zeros(6, 1, CV_64F);
        meas = cv::Mat::zeros(3, 1, CV_64F);
        cv::setIdentity(kf.transitionMatrix);
        for (int i = 0; i < 3; ++i) {
            kf.transitionMatrix.at<double>(i, i + 3) = dt;
        }
        kf.measurementMatrix = cv::Mat::zeros(3, 6, CV_64F);
        for (int i = 0; i < 3; ++i) {
            kf.measurementMatrix.at<double>(i, i) = 1.0;
        }
        cv::setIdentity(kf.processNoiseCov, cv::Scalar::all(1e-2));
        cv::setIdentity(kf.measurementNoiseCov, cv::Scalar::all(1e-1));
        cv::setIdentity(kf.errorCovPost, cv::Scalar::all(1));
    }

    cv::Vec3d update(const cv::Vec3d& measurement) {
        cv::Mat pred = kf.predict();
        for (int i = 0; i < 3; ++i)
            meas.at<double>(i) = measurement[i];
        kf.correct(meas);
        return cv::Vec3d(kf.statePost.at<double>(0), kf.statePost.at<double>(1), kf.statePost.at<double>(2));
    }

    cv::Vec3d predictOnly() {
        cv::Mat pred = kf.predict();
        return cv::Vec3d(pred.at<double>(0), pred.at<double>(1), pred.at<double>(2));
    }

private:
    cv::KalmanFilter kf;
    cv::Mat state;
    cv::Mat meas;
    double dt;
};

extern bool g_shouldSaveFrame;

// utility
bool loadCameraParams(const std::string& filename, aruco::CameraParameters& camParams);
std::map<int, MarkerPose> loadMap(const std::string& filename, float markerSize);
double calculateConfidence(double reprojection_error, double angle_deg, double distance, float markerSize);

// 主邏輯(雙眼:eyeId 0=左 1=右;timestampNs 供雙眼融合時間對齊)
std::string processImage(const cv::Mat& frame, int eyeId, long long timestampNs);
// No callbacks. Empty Mat = unavailable eye; resultEye -1 = paired midpoint, 0/1 = single.
std::string processStereoImages(const cv::Mat& left, long long leftTs,
    const cv::Mat& right, long long rightTs, int& resultEye);

// ArUco 覆蓋密度:取走上次呼叫以來的統計並歸零。visible = 最近一批看到幾顆(雙眼合併、同 ID 一次、只算地圖內),
// avgVisible = 這段期間平均每批看到幾顆(含 0 顆)。這段期間沒處理任何影像時回 false。
bool takeArucoCoverage(int& visible, float& avgVisible);
void initializeSLAM(const std::string& camPath, const std::string& mapPath, float markerSize, double _MaxDetectDistance);

// 補載某一眼的相機內參(0=左, 1=右);initializeSLAM 已載入左眼,右眼用此補載真正右眼內參
void setCameraParam(int eyeId, const std::string& camPath);

// 相機↔HMD 外參:把 SLAM 算的「相機位姿」修正成「HMD/眼睛位姿」(Meta LENS_POSE)
// eyeId 0=左 1=右;translation(公尺,相機在 HMD 參考系的位置)、rotationQuat(相機在參考系的朝向,[x,y,z,w])
void setCameraExtrinsic(int eyeId, float tx, float ty, float tz, float qx, float qy, float qz, float qw);


#endif
