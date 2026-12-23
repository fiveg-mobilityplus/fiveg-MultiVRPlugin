package com.multivr;

import android.app.Application;
import android.content.Context;
import android.graphics.ImageFormat;
import android.hardware.camera2.*;
import android.hardware.camera2.params.OutputConfiguration;
import android.hardware.camera2.params.SessionConfiguration;
import android.media.Image;
import android.media.ImageReader;
import android.os.Handler;
import android.os.HandlerThread;
import android.util.Log;
import android.util.Range;
import android.util.Size;
import androidx.annotation.NonNull;

import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.List;
import java.util.concurrent.Executors;

import android.media.AudioFormat;

import android.hardware.camera2.CameraCharacteristics.Key;

import android.media.AudioManager;

import org.webrtc.*;
import android.graphics.SurfaceTexture;
import android.view.Surface;
import android.opengl.GLES11Ext;
import org.webrtc.audio.*;   

public class CameraViewModelDouble {

    private static final CameraViewModelDouble instance = new CameraViewModelDouble();

    public static CameraViewModelDouble getInstance() {
        return instance;
    }

    private static final String LOG_TAG = "com.multivr";
    private static final int IMAGE_BUFFER_SIZE = 3;
    private static final int CAMERA_SOURCE_PASSTHROUGH = 0;

    public enum Position {
        Left,
        Right,
        Unknown;

        public static Position fromInt(Integer value) {
            if (value == null) return Unknown;
            switch (value) {
                case 0: return Left;
                case 1: return Right;
                default: return Unknown;
            }
        }
    }

    public static class CameraConfig {
        public String id;
        public int width;
        public int height;
        public float[] lensTranslation;
        public float[] lensRotation;
        public boolean isPassthrough;
        public Position position;
        public final CameraCharacteristics characteristics; 

        public CameraConfig(String id, int width, int height, float[] lensTranslation, float[] lensRotation, boolean isPassthrough, Position position , CameraCharacteristics characteristics) {
            this.id = id;
            this.width = width;
            this.height = height;
            this.lensTranslation = lensTranslation;
            this.lensRotation = lensRotation;
            this.isPassthrough = isPassthrough;
            this.position = position;
            this.characteristics = characteristics;
        }
    }

    private CameraManager cameraManager;
    private List<CameraConfig> cameraConfigs = new ArrayList<>();
    
    private ImageReader imageReaderLeft;
    private CameraDevice cameraLeft;
    private CameraCaptureSession sessionLeft;
    
    private ImageReader imageReaderRight;
    private CameraDevice cameraRight;
    private CameraCaptureSession sessionRight;

    private HandlerThread backgroundThread = new HandlerThread("CameraBackground");
    private Handler backgroundHandler;
    private final StereoFrameQueue slamFrames = new StereoFrameQueue();
    private final java.util.concurrent.ScheduledExecutorService slamWorker =
        Executors.newSingleThreadScheduledExecutor();
    private long lastPairLog;
    // Written only on CameraBackground; count delivered Images, not inferred sensor FPS.
    private long inputWindowStart;
    private final long[] inputFrames = new long[2];
    private final double[] copyMs = new double[2];

    private static final CameraCharacteristics.Key<Integer> KEY_POSITION =
        new CameraCharacteristics.Key<>("com.meta.extra_metadata.position", Integer.class);

    private static final CameraCharacteristics.Key<Integer> KEY_SOURCE =
        new CameraCharacteristics.Key<>("com.meta.extra_metadata.camera_source", Integer.class);


    private Context ApplicationContext;

    // markerless:開相機尺寸要跟 Camera2 標定、地圖一致(640×480,同 Unity)。0 = 沿用 1280×1280(ArUco 標定尺寸)
    private static volatile int slamWidth = 0, slamHeight = 0;

    /**
     * 用這台頭盔自己的 Camera2 參數寫雙目標定(mapper_S 格式)到 path,成功時開相機尺寸改成 w×h。
     * C++ InitSlam_Markless 在開相機之前呼叫(那時 InitViewModel 還沒跑,所以 Context 由 C++ 傳 GameActivity)。
     * 缺參數或出錯回 false,C++ 端改用 metamap-cam.yml。
     */
    public static boolean writeCamera2Calib(Context ctx, String path, int w, int h) {
        try {
            CameraManager cm = (CameraManager) ctx.getSystemService(Context.CAMERA_SERVICE);
            String leftId = null, rightId = null;
            for (String id : cm.getCameraIdList()) {
                Integer pos = cm.getCameraCharacteristics(id).get(KEY_POSITION);
                if (pos != null && pos == 0) leftId = id;
                if (pos != null && pos == 1) rightId = id;
            }
            if (leftId == null || rightId == null) { leftId = "50"; rightId = "51"; }   // 同 openCamera 的退路
            CameraCharacteristics l = cm.getCameraCharacteristics(leftId);
            CameraCharacteristics r = cm.getCameraCharacteristics(rightId);
            float[] il = l.get(CameraCharacteristics.LENS_INTRINSIC_CALIBRATION), ir = r.get(CameraCharacteristics.LENS_INTRINSIC_CALIBRATION);
            float[] ql = l.get(CameraCharacteristics.LENS_POSE_ROTATION), qr = r.get(CameraCharacteristics.LENS_POSE_ROTATION);
            float[] tl = l.get(CameraCharacteristics.LENS_POSE_TRANSLATION), tr = r.get(CameraCharacteristics.LENS_POSE_TRANSLATION);
            android.graphics.Rect al = l.get(CameraCharacteristics.SENSOR_INFO_ACTIVE_ARRAY_SIZE);
            android.graphics.Rect ar = r.get(CameraCharacteristics.SENSOR_INFO_ACTIVE_ARRAY_SIZE);
            if (il == null || ir == null || ql == null || qr == null || tl == null || tr == null || al == null || ar == null
                    || il.length < 4 || ir.length < 4) {
                CameraBridge.PrintLog("[Camera2Calib] 缺少標定參數(intrinsic/pose/activeArray),改用 metamap-cam.yml");
                return false;
            }
            String yml = Camera2Calib.yaml(w, h, il, ql, tl, al.width(), al.height(), ir, qr, tr, ar.width(), ar.height());
            try (java.io.FileOutputStream fo = new java.io.FileOutputStream(path)) { fo.write(yml.getBytes("UTF-8")); }
            slamWidth = w;
            slamHeight = h;
            CameraBridge.PrintLog("[Camera2Calib] " + leftId + "/" + rightId + " fx=" + il[0] + " active="
                + al.width() + "x" + al.height() + " -> " + w + "x" + h + " " + path);
            return true;
        } catch (Throwable t) {
            CameraBridge.PrintLog("[Camera2Calib] 失敗,改用 metamap-cam.yml: " + t);
            return false;
        }
    }


    private final java.util.concurrent.Executor cameraSessionExecutor = Executors.newCachedThreadPool();

    //webrtc
    public SurfaceTexture cameraTexture;
    public Surface gpuSurface;
    private int oesTextureId;
    public SurfaceTextureHelper surfaceTextureHelper;
    public CapturerObserver capturerObserver;
    public PeerConnection peerConnection;
    public PeerConnectionFactory peerConnectionFactory;
    
    public VideoTrack remoteVideoTrack;
    public AudioTrack remoteAudioTrack;
    public VideoTrack localVideoTrack;
    public AudioTrack localAudioTrack;
    public PeerConnection.RTCConfiguration rtcConfig;

    public org.webrtc.YuvConverter yuvConverter = new org.webrtc.YuvConverter();





    public void InitViewModel(Context context) {
        if (cameraManager != null) return; 


        ApplicationContext = context;


    }

    public void init() {


        //Setup Camera
        cameraManager = (CameraManager) ApplicationContext.getSystemService(Context.CAMERA_SERVICE);

        backgroundThread.start();
        backgroundHandler = new Handler(backgroundThread.getLooper());
        slamWorker.scheduleWithFixedDelay(this::processPendingFrames, 0, 2,
            java.util.concurrent.TimeUnit.MILLISECONDS);


             //webrtc
        initGlobalWebRTC();


        cameraConfigs.clear();
        CameraBridge.PrintLog("Init cameras...");

        try {
            for (String cameraId : cameraManager.getCameraIdList()) {
                CameraCharacteristics characteristics = cameraManager.getCameraCharacteristics(cameraId);
                Size size = characteristics.get(CameraCharacteristics.SENSOR_INFO_PIXEL_ARRAY_SIZE);
                Integer positionInt = characteristics.get(KEY_POSITION);
                Integer sourceInt = characteristics.get(KEY_SOURCE);
                float[] lensTranslation = characteristics.get(CameraCharacteristics.LENS_POSE_TRANSLATION);
                float[] lensRotation = characteristics.get(CameraCharacteristics.LENS_POSE_ROTATION);

                // [外參] 印出相機↔HMD 外參,確認數值/是否 passthrough(走 CameraBridge.PrintLog → UE .log)
                CameraBridge.PrintLog("LensPose cam=" + cameraId
                    + " pos=" + positionInt + " src=" + sourceInt
                    + " passthrough=" + (sourceInt != null && sourceInt == CAMERA_SOURCE_PASSTHROUGH)
                    + " lensT(m)=" + java.util.Arrays.toString(lensTranslation)
                    + " lensR(quat)=" + java.util.Arrays.toString(lensRotation));

                CameraConfig config = new CameraConfig(
                    cameraId,
                    size != null ? size.getWidth() : 0,
                    size != null ? size.getHeight() : 0,
                    lensTranslation != null ? lensTranslation : new float[] {},
                    lensRotation != null ? lensRotation : new float[] {},
                    sourceInt != null && sourceInt == CAMERA_SOURCE_PASSTHROUGH,
                    Position.fromInt(positionInt),
                    characteristics
                );
                cameraConfigs.add(config);
                CameraBridge.PrintLog("Found Camera: " + cameraId + " Pos: " + config.position);
            }
        } catch (CameraAccessException e) {
            CameraBridge.PrintLog(e.getMessage());
        }
    }

    // WebSocket 重連(例如 recenter 時 app 短暫失焦)後 server 會重送 init_player_info,
    // 整套流程會再走到 ActiveCamera → openCamera。init() 裡的 backgroundThread.start()
    // 不能呼叫第二次(IllegalThreadStateException → 閃退),相機也已經開著,所以只開一次。
    private boolean cameraOpenRequested = false;

    public void openCamera() {
        if (cameraOpenRequested) {
            CameraBridge.PrintLog("openCamera: cameras already running, skip");
            return;
        }
        cameraOpenRequested = true;
        init();

        CameraConfig leftConfig = null;
        CameraConfig rightConfig = null;

        for (CameraConfig config : cameraConfigs) {
            if (config.position == Position.Left) leftConfig = config;
            if (config.position == Position.Right) rightConfig = config;
        }

        if (leftConfig == null || rightConfig == null) {
            CameraBridge.PrintLog("Position key missing, checking IDs 50/51...");
            for (CameraConfig config : cameraConfigs) {
                if (config.id.equals("50")) leftConfig = config;
                if (config.id.equals("51")) rightConfig = config;
            }
        }

        if (leftConfig == null || rightConfig == null) {
            CameraBridge.PrintLog("Could not find stereo pair!");
            return;
        }

        // [雙眼外參] 把兩眼各自的 LENS_POSE 傳給 slam,融合前才能把兩眼相機位姿都修正到同一 HMD 中心。
        if (leftConfig.lensTranslation != null && leftConfig.lensTranslation.length >= 3
            && leftConfig.lensRotation != null && leftConfig.lensRotation.length >= 4) {
            SetLensPoseEye(0, leftConfig.lensTranslation, leftConfig.lensRotation);
            CameraBridge.PrintLog("SetLensPoseEye(0) sent for cam id=" + leftConfig.id);
        } else {
            CameraBridge.PrintLog("SetLensPoseEye(0) SKIPPED: no lens pose for cam id=" + leftConfig.id + " (融合會退回單眼)");
        }
        if (rightConfig.lensTranslation != null && rightConfig.lensTranslation.length >= 3
            && rightConfig.lensRotation != null && rightConfig.lensRotation.length >= 4) {
            SetLensPoseEye(1, rightConfig.lensTranslation, rightConfig.lensRotation);
            CameraBridge.PrintLog("SetLensPoseEye(1) sent for cam id=" + rightConfig.id);
        } else {
            CameraBridge.PrintLog("SetLensPoseEye(1) SKIPPED: no lens pose for cam id=" + rightConfig.id + " (融合會退回單眼)");
        }



         //WebRTC gpu
        // ❶ 建立 OES texture（OpenGL）
        oesTextureId = GlUtil.generateTexture(GLES11Ext.GL_TEXTURE_EXTERNAL_OES);

        // ❷ 建立 SurfaceTexture
        int desiredWidth = 1280;
        int desiredHeight = 1280;
        cameraTexture = new SurfaceTexture(oesTextureId);
        cameraTexture.setDefaultBufferSize(desiredWidth, desiredHeight);

        // ❸ 建立 GPU Surface
        gpuSurface = new Surface(cameraTexture);






        Size commonSize = chooseCommonSize(leftConfig.id, rightConfig.id);
        CameraBridge.PrintLog("Selected Common Size: " + commonSize);

        CameraBridge.PrintLog("Opening Left Camera: " + leftConfig.id);
        openSingleCamera(leftConfig, 0, commonSize);

        CameraBridge.PrintLog("Opening Right Camera: " + rightConfig.id);
        openSingleCamera(rightConfig, 1, commonSize);
    }

    private Size chooseCommonSize(String leftId, String rightId) {
        try {
            Size[] leftSizes = cameraManager.getCameraCharacteristics(leftId)
                .get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP)
                .getOutputSizes(ImageFormat.YUV_420_888);
            
            Size[] rightSizes = cameraManager.getCameraCharacteristics(rightId)
                .get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP)
                .getOutputSizes(ImageFormat.YUV_420_888);

            List<Size> common = new ArrayList<>();
            for (Size l : leftSizes) {
                for (Size r : rightSizes) {
                    if (l.equals(r)) common.add(l);
                }
            }

            if (!common.isEmpty()) {
                if (slamWidth > 0) {
                    for (Size s : common) {
                        if (s.getWidth() == slamWidth && s.getHeight() == slamHeight) {
                            CameraBridge.PrintLog("markerless: Camera2 calibration size " + s);
                            return s;
                        }
                    }
                    CameraBridge.PrintLog("markerless: " + slamWidth + "x" + slamHeight + " not supported by both cameras, falling back");
                }
                // Force 1280x1280 to match calibration YAML (meta_camera_*.yml 是在 1280 校正)
                for (Size s : common) {
                    if (s.getWidth() == 1280 && s.getHeight() == 1280) {
                        CameraBridge.PrintLog("Found exact match for calibration: 1280x1280");
                        return s;
                    }
                }
                CameraBridge.PrintLog("1280x1280 not supported by both cameras, using default.");
            }
        } catch (Exception e) {
            CameraBridge.PrintLog("Error choosing size: " + e);
        }
        return new Size(1280, 1280);
    }

    private void openSingleCamera(CameraConfig config, int eyeId, Size size) {
        ImageReader reader = ImageReader.newInstance(size.getWidth(), size.getHeight(), ImageFormat.YUV_420_888, IMAGE_BUFFER_SIZE);
        
        if (eyeId == 0) imageReaderLeft = reader;
        else imageReaderRight = reader;

        reader.setOnImageAvailableListener(r -> {
            Image image = r.acquireLatestImage();
            if (image != null) {
                processImage(image, eyeId);
            }
        }, backgroundHandler);

        try {
            cameraManager.openCamera(config.id, new CameraDevice.StateCallback() {
                @Override
                public void onOpened(@NonNull CameraDevice camera) {
                    if (eyeId == 0) cameraLeft = camera; else cameraRight = camera;
                    createSession(camera, reader, eyeId , eyeId == 1);
                }

                @Override
                public void onDisconnected(@NonNull CameraDevice camera) {
                    CameraBridge.PrintLog("Camera " + camera.getId() + " disconnected");
                }

                @Override
                public void onError(@NonNull CameraDevice camera, int error) {
                    CameraBridge.PrintLog("Camera " + camera.getId() + " error: " + error);
                }
            }, backgroundHandler);
        } catch (CameraAccessException e) {
            CameraBridge.PrintLog(e.getMessage());
        }
    }

    private void createSession(CameraDevice camera, ImageReader reader, int eyeId , boolean IsWithWebRTC) {
        try {
            List<OutputConfiguration> outputs = new ArrayList<>();


            outputs.add(new OutputConfiguration(reader.getSurface()));
            if(IsWithWebRTC)
            {
                outputs.add(new OutputConfiguration(gpuSurface));
            }


            SessionConfiguration config = new SessionConfiguration(
                SessionConfiguration.SESSION_REGULAR,
                outputs,
                cameraSessionExecutor,
                new CameraCaptureSession.StateCallback() {
                    @Override
                    public void onConfigured(@NonNull CameraCaptureSession session) {

                        
                                 cameraTexture.setOnFrameAvailableListener(surfaceTexture -> {
                                        surfaceTextureHelper.getHandler().post(() -> {

                                            //CameraBridge.PrintLog("MultiVRJava : OnFrameAvailableListener");

                                            cameraTexture.updateTexImage();

                                            float[] transformMatrix = new float[16];
                                            cameraTexture.getTransformMatrix(transformMatrix);

                                            android.graphics.Matrix graphicsMatrix = org.webrtc.RendererCommon.convertMatrixToAndroidGraphicsMatrix(transformMatrix);


                                            int desiredWidth = 1280;
                                            int desiredHeight = 1280;

                                            VideoFrame.Buffer buffer = new org.webrtc.TextureBufferImpl(
                                            desiredWidth, 
                                            desiredHeight, 
                                            VideoFrame.TextureBuffer.Type.OES, 
                                            oesTextureId, // 這是步驟 1 產生的 ID
                                            graphicsMatrix, 
                                            surfaceTextureHelper.getHandler(), 
                                            yuvConverter, 
                                            null
                                              );    



                                            VideoFrame frame = new VideoFrame(buffer, 0 , System.nanoTime());
                                            capturerObserver.onFrameCaptured(frame);
                                            frame.release();
                                        });
                                    });


                        if (eyeId == 0) sessionLeft = session; else sessionRight = session;
                        startPreview(camera, session, reader);
                    }

                    @Override
                    public void onConfigureFailed(@NonNull CameraCaptureSession session) {
                        CameraBridge.PrintLog("Failed to configure session for " + camera.getId());
                    }
                });
            camera.createCaptureSession(config);
        } catch (CameraAccessException e) {
            CameraBridge.PrintLog(e.getMessage());
        }
    }

    private void startPreview(CameraDevice camera, CameraCaptureSession session, ImageReader reader) {
        try {
            CaptureRequest.Builder builder = camera.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW);
            builder.addTarget(reader.getSurface());

            builder.set(CaptureRequest.CONTROL_MODE, CaptureRequest.CONTROL_MODE_AUTO);
            builder.set(CaptureRequest.CONTROL_AF_MODE, CaptureRequest.CONTROL_AF_MODE_OFF); 
            builder.set(CaptureRequest.CONTROL_AE_MODE, CaptureRequest.CONTROL_AE_MODE_ON);
            // 對齊 camerademo:不做曝光補償(它完全不設,用 TEMPLATE_PREVIEW 預設)。
            // 原本設 -2 會把畫面壓暗兩級 → marker 黑白邊界信噪比下降、cornerSubPix 子像素精度變差 → 角點抖 → 位姿抖;
            // 而且變暗會把畫面推向 slam.cpp isHalfOccluded 的暗度門檻,可能把正常畫面誤判成遮擋而丟棄。
            // builder.set(CaptureRequest.CONTROL_AE_EXPOSURE_COMPENSATION, -2);
            builder.set(CaptureRequest.NOISE_REDUCTION_MODE, CaptureRequest.NOISE_REDUCTION_MODE_FAST);
            builder.set(CaptureRequest.EDGE_MODE, CaptureRequest.EDGE_MODE_FAST);
            builder.set(CaptureRequest.COLOR_CORRECTION_ABERRATION_MODE, CaptureRequest.COLOR_CORRECTION_ABERRATION_MODE_FAST);
            
            session.setRepeatingRequest(builder.build(), null, backgroundHandler);
            CameraBridge.PrintLog("Preview started for " + camera.getId() + " [SLAM Configured]");
        } catch (CameraAccessException e) {
            CameraBridge.PrintLog(e.getMessage());
        }
    }

    private static boolean debugImagesSaved = false;

    // SLAM 節流(C++ MultiVRGIS::ApplyPerfSettings 透過 JNI 設定)。
    // 相機每眼約 55fps、每張複製約 5.5ms,但 SLAM 每秒只吃得下約 10 對 → 大部分複製白做。
    // 在複製「之前」就丟:0 = 不節流(原本行為),>0 = 每眼最少間隔,<0 = 全丟(暫停)。
    private static volatile long slamFrameIntervalNs = 0;
    private final long[] lastKeptTs = new long[2];
    public static void setSlamFrameInterval(double seconds) {
        slamFrameIntervalNs = seconds < 0 ? -1 : (long) (seconds * 1e9);
    }

    // Copy before closing Image; only the worker enters native SLAM.
    private void processImage(Image image, int eye) {
        long arrival = System.nanoTime();
        if (inputWindowStart == 0) inputWindowStart = arrival;
        inputFrames[eye]++;
        try {
            long iv = slamFrameIntervalNs;
            if (iv < 0 || (iv > 0 && image.getTimestamp() - lastKeptTs[eye] < iv)) return;   // finally 會 close
            lastKeptTs[eye] = image.getTimestamp();
            Image.Plane y = image.getPlanes()[0];
            slamFrames.offer(y.getBuffer(), y.getRowStride(), y.getPixelStride(),
                image.getWidth(), image.getHeight(), eye, image.getTimestamp(), arrival);
        } catch (RuntimeException e) {
            CameraBridge.PrintLog("[STEREO] image copy failed: " + e);
        } finally {
            image.close();
            long now = System.nanoTime();
            copyMs[eye] += (now - arrival) / 1e6;
            double seconds = (now - inputWindowStart) / 1e9;
            if (seconds >= 1.0) {
                CameraBridge.PrintLog("[STEREOINPUT] windowSec=" + seconds
                    + " leftFrames=" + inputFrames[0] + " rightFrames=" + inputFrames[1]
                    + " leftFps=" + inputFrames[0] / seconds + " rightFps=" + inputFrames[1] / seconds
                    + " leftCopyAvgMs=" + (inputFrames[0] == 0 ? 0 : copyMs[0] / inputFrames[0])
                    + " rightCopyAvgMs=" + (inputFrames[1] == 0 ? 0 : copyMs[1] / inputFrames[1]));
                inputWindowStart = now;
                inputFrames[0] = inputFrames[1] = 0;
                copyMs[0] = copyMs[1] = 0;
            }
        }
    }

    private void processPendingFrames() {
        StereoFrameQueue.Frame[] frames = slamFrames.poll(System.nanoTime());
        if (frames == null) return;
        long start = System.nanoTime();
        StereoFrameQueue.Frame l = frames[0].eye == 0 ? frames[0] : null;
        StereoFrameQueue.Frame r = frames.length == 2 ? frames[1] :
            (frames[0].eye == 1 ? frames[0] : null);
        try {
            SendArucoPair(l == null ? null : l.pixels, l == null ? 0 : l.width,
                l == null ? 0 : l.height, l == null ? 0 : l.timestamp,
                l == null ? 0 : (start - l.arrival) / 1e9,
                r == null ? null : r.pixels, r == null ? 0 : r.width,
                r == null ? 0 : r.height, r == null ? 0 : r.timestamp,
                r == null ? 0 : (start - r.arrival) / 1e9);
            if (start - lastPairLog >= 1_000_000_000L) {
                lastPairLog = start;
                CameraBridge.PrintLog("[STEREO] mode=" + (frames.length == 2 ? "pair" : "single")
                    + " leftTs=" + (l == null ? 0 : l.timestamp)
                    + " rightTs=" + (r == null ? 0 : r.timestamp)
                    + " dtMs=" + (l == null || r == null ? -1 : Math.abs(l.timestamp - r.timestamp) / 1e6)
                    + " leftQueueMs=" + (l == null ? -1 : (start - l.arrival) / 1e6)
                    + " rightQueueMs=" + (r == null ? -1 : (start - r.arrival) / 1e6)
                    + " processMs=" + (System.nanoTime() - start) / 1e6
                    + " dropped=" + slamFrames.dropped());
            }
        } catch (Exception e) {
            CameraBridge.PrintLog("[STEREO] processing failed: " + e);
        } finally {
            for (StereoFrameQueue.Frame frame : frames) slamFrames.recycle(frame);
        }
    }

    private static native void SendArucoPair(
        ByteBuffer left, int leftWidth, int leftHeight, long leftTs, double leftQueueSeconds,
        ByteBuffer right, int rightWidth, int rightHeight, long rightTs, double rightQueueSeconds);

    private void postEvent(String msg) { Log.v(LOG_TAG, msg); }
    private void logv(String msg) { if (msg != null) Log.v(LOG_TAG, msg); }
    private void loge(String msg) { if (msg != null) Log.e(LOG_TAG, msg); }

    public static native void SendCameraData(
        ByteBuffer y, int yStride,
        int width, int height, int eye, long timestamp
    );

    // 雙眼 ArUco:餵 processImage 引擎(與 SendCameraData→mapper_S 那條各自獨立)
    public static native void SendArucoData(
        ByteBuffer y, int yStride,
        int width, int height, int eye, long timestamp
    );

    // 雙眼各自的 LENS_POSE 外參(eyeId 0=左 1=右)
    public static native void SetLensPoseEye(int eyeId, float[] translation, float[] rotation);



            public static native void SendWebRTCImage(
    ByteBuffer y, int yStride,
    ByteBuffer u, int uStride, int uPixelStride,
    ByteBuffer v, int vStride, int vPixelStride,
    int width, int height
    );




    
    //*** WebRTC */

private final VideoSink frameChecker = new VideoSink() {
    private int times = 0;

    @Override
    public void onFrame(VideoFrame frame) {
        // 獲取 I420 數據
        VideoFrame.I420Buffer i420 = frame.getBuffer().toI420();
        
        if (i420 != null) {
            // 呼叫你宣告的 native 方法
            // SendWebRTCImage(
            //     i420.getDataY(), i420.getStrideY(),
            //     i420.getDataU(), i420.getStrideU(), 1, // I420 的 PixelStride 通常是 1
            //     i420.getDataV(), i420.getStrideV(), 1,
            //     i420.getWidth(),
            //     i420.getHeight()
            // );

            if (++times % 5 == 0) {
                CameraBridge.PrintLog("MultiVRJava : 已傳送影格至 Unreal - " 
                    + i420.getWidth() + "x" + i420.getHeight());
            }

            // 必須釋放，否則會 Memory Leak
            i420.release();
        }
    }
};




    public void OnCallOffer()
    {

        CreateNewConnection();

        // 建立一個 SdpObserver 的實作
        SdpObserver sdpObserver = new SdpObserver() {
            @Override
            public void onCreateSuccess(SessionDescription desc) {
                // 當 Offer 創建成功，設定為本地描述並透過 Signaling Server 送出
                peerConnection.setLocalDescription(this, desc);
                
                // 這裡呼叫你自己的信令客戶端送出 Offer
                CameraBridge.SendLocalOffer(desc.description);
                
                
                CameraBridge.PrintLog("MultiVRJava : SDP Offer Created and Sent");
            }

            @Override
            public void onSetSuccess() {
                CameraBridge.PrintLog("MultiVRJava : SDP Set Success");
            }

            @Override
            public void onCreateFailure(String error) {
                CameraBridge.PrintLog("MultiVRJava : SDP Create Failure: " + error);
            }

            @Override
            public void onSetFailure(String error) {
                CameraBridge.PrintLog("MultiVRJava : SDP Set Failure: " + error);
            }
        
        };

        // 建立媒體約束（通常用於指定是否接收影音）
        MediaConstraints constraints = new MediaConstraints();
        constraints.mandatory.add(new MediaConstraints.KeyValuePair("OfferToReceiveAudio", "true"));
        constraints.mandatory.add(new MediaConstraints.KeyValuePair("OfferToReceiveVideo", "true"));

        // 執行創建 Offer
        peerConnection.createOffer(sdpObserver, constraints);

    }

    public void OnRemoteOffer(String sdp)
    {
        
        // 1. 將收到的字串轉成 SessionDescription 物件 (OFFER 類型)
            SessionDescription remoteDesc = new SessionDescription(SessionDescription.Type.OFFER, sdp);

            // 2. 設定 Remote Description
            peerConnection.setRemoteDescription(new SdpObserver() {
                @Override
                public void onSetSuccess() {
                    CameraBridge.PrintLog("MultiVRJava : Remote Offer Set Success, creating Answer...");
                    
                    // 3. 設定成功後，接著創建 Answer
                    peerConnection.createAnswer(new SdpObserver() {
                        @Override
                        public void onCreateSuccess(SessionDescription answer) {
                            // 4. 創建成功後，設定自己的 Local Description
                            peerConnection.setLocalDescription(this, answer);
                            
                            // 5. 透過信令伺服器把 Answer 傳回給對方
                            CameraBridge.SendLocalAnswer(answer.description);
                            CameraBridge.PrintLog("MultiVRJava : Answer Created and Sent");
                        }

                        @Override
                        public void onSetSuccess() {
                            CameraBridge.PrintLog("MultiVRJava : Local Answer Set Success");
                        }

                        @Override
                        public void onCreateFailure(String s) {
                            CameraBridge.PrintLog("MultiVRJava : Create Answer Failed: " + s);
                        }

                        @Override
                        public void onSetFailure(String s) {
                            CameraBridge.PrintLog("MultiVRJava : Set Local Answer Failed: " + s);
                        }
                    }, new MediaConstraints()); // 這裡也可以傳入特定的傳輸約束
                }

                @Override
                public void onSetFailure(String s) {
                    CameraBridge.PrintLog("MultiVRJava : Set Remote Offer Failed: " + s);
                }

                @Override
                public void onCreateSuccess(SessionDescription sessionDescription) {}

                @Override
                public void onCreateFailure(String s) {}
            }, remoteDesc);




    }

    public void OnRemoteAnswer(String sdp)
    {

        // 1. 將收到的字串轉成 SessionDescription 物件 (注意類型是 ANSWER)
        SessionDescription remoteAnswerDesc = new SessionDescription(SessionDescription.Type.ANSWER, sdp);

        // 2. 設定 Remote Description
        peerConnection.setRemoteDescription(new SdpObserver() {
            @Override
            public void onSetSuccess() {
                // 到這一步，SDP 的交換就正式完成了！
                CameraBridge.PrintLog("MultiVRJava : Remote Answer Set Success. WebRTC Handshake Complete!");


            }

            @Override
            public void onSetFailure(String s) {
                CameraBridge.PrintLog("MultiVRJava : Set Remote Answer Failed: " + s);
            }

            @Override
            public void onCreateSuccess(SessionDescription sessionDescription) {
                // Answer 階段不需要 Create，所以這裡留空
            }

            @Override
            public void onCreateFailure(String s) {
                // Answer 階段不需要 Create，所以這裡留空
            }
        }, remoteAnswerDesc);



        
    }

    public void OnRemoteIceCandidate(String sdpMid , int sdpMLineIndex , String candidate)
    {

        // 確保傳入的參數類型正確：String, int, String
        IceCandidate iceCandidate = new IceCandidate(sdpMid, sdpMLineIndex, candidate);

        // 將對方的 Candidate 加入 PeerConnection
        peerConnection.addIceCandidate(iceCandidate);

        
    }

    public void CloseWebRTC()
    {
        if (peerConnection != null) 
        {
             CameraBridge.PrintLog("MultiVRJava : >>> CloseWebRTC aaaaaaa <<<");
            // 注意：close() 是非同步通知，dispose() 才是真正釋放
            disposeWebRTC();

            
          
        }
    }

    public void disposeWebRTC()
    {
        try {
        // 1. 停止並移除所有 Media Tracks
        // 這會確保 onFrame 或音訊回調立即停止，防止數據繼續往 Unreal 送
        
        if (remoteVideoTrack != null) {
            // yourVideoSink 是你實作的 VideoSink 介面
            remoteVideoTrack.removeSink(frameChecker); 
            remoteVideoTrack = null;
        }

        CameraBridge.PrintLog("MultiVRJava : >>> Dispose <<<");
        

        if (remoteAudioTrack != null) {
            remoteAudioTrack.setEnabled(false);
            remoteAudioTrack = null;

            CameraBridge.PrintLog("MultiVRJava : >>> remoteAudioTrack Clear <<<");
        }

        // 2. 關閉 PeerConnection (最核心動作)
        // dispose() 會釋放 ICE 代理、中斷所有 Transceivers 並釋放網路端口
        if (peerConnection != null) 
        {
             CameraBridge.PrintLog("MultiVRJava : >>> aaaaaaaaaaaaaaaaaaa <<<");
            // 注意：close() 是非同步通知，dispose() 才是真正釋放
            peerConnection.close();
            CameraBridge.PrintLog("MultiVRJava : >>> PeerConnection Closed <<<");
            
            peerConnection.dispose(); 
            peerConnection = null;
            CameraBridge.PrintLog("MultiVRJava : >>> peerConnection Disposed & Nullified <<<");
        }

        // 3. 重置 Android 系統音訊模式
        // 這是解決你 Log 中 Audio Mixer Timeout 的關鍵！
         AudioManager audioManager = (AudioManager) ApplicationContext.getSystemService(ApplicationContext.AUDIO_SERVICE);
 
        if (audioManager != null) {
                audioManager.setMode(AudioManager.MODE_NORMAL);
                audioManager.abandonAudioFocus(null);
            CameraBridge.PrintLog("MultiVRJava -> audio back success.");
        }


        CameraBridge.PrintLog("MultiVRJava : >>> Full Cleanup Finished <<<");
        


    } catch (Exception e) {
        CameraBridge.PrintLog("MultiVRJava : Error during cleanup: " + e.getMessage());
    }
    }


    public void initGlobalWebRTC() 
    {
        // 1️⃣ 建立 EglBase (GL context)
        EglBase eglBase = EglBase.create();  // 預設 context

        // 2️⃣ 建立 SurfaceTextureHelper
        surfaceTextureHelper = SurfaceTextureHelper.create("RTC-Capture", eglBase.getEglBaseContext());


        // 3️⃣ 建立硬體編解碼工廠 (關鍵！)
        // 必須傳入 eglBase.getEglBaseContext()，否則無法處理你從 GPU 丟過來的 Texture
        VideoEncoderFactory encoderFactory = new DefaultVideoEncoderFactory(
            eglBase.getEglBaseContext(), true, true);
        VideoDecoderFactory decoderFactory = new DefaultVideoDecoderFactory(
            eglBase.getEglBaseContext());

            
        // 4️⃣ 初始化 Options
        PeerConnectionFactory.InitializationOptions options = 
            PeerConnectionFactory.InitializationOptions.builder(ApplicationContext)
            .createInitializationOptions();
        PeerConnectionFactory.initialize(options);


        //創建對象
        // 1. 建立 AudioDeviceModule (這就是你的「喇叭與麥克風」驅動)
        org.webrtc.audio.AudioDeviceModule adm = org.webrtc.audio.JavaAudioDeviceModule.builder(ApplicationContext)
            .setUseStereoInput(true) // VR 設備通常支援立體聲採集
            .setUseStereoOutput(true)
            //.setAudioEncoding(AudioFormat.ENCODING_PCM_16BIT)
            // 開啟硬體回音消除（VR 非常需要，否則對方會聽到自己的回音）
            .setUseHardwareAcousticEchoCanceler(true) 
            .setUseHardwareNoiseSuppressor(true)
            .createAudioDeviceModule();
            

        // 5️⃣ 建立 Factory (加入 Encoder/Decoder Factory)
        peerConnectionFactory = PeerConnectionFactory.builder()
            .setAudioDeviceModule(adm) // 關鍵：有了這行，WebRTC 才知道怎麼用手機的喇叭
            .setVideoEncoderFactory(encoderFactory) // ⬅️ 加入這行
            .setVideoDecoderFactory(decoderFactory) // ⬅️ 加入這行
            .createPeerConnectionFactory();


        //本地影像
        VideoSource videoSource = peerConnectionFactory.createVideoSource(false);  
        videoSource.adaptOutputFormat(640, 480, 30);

        // 建立 CapturerObserver，讓你的 frame 能送進 videoSource
        capturerObserver = videoSource.getCapturerObserver();
        localVideoTrack = peerConnectionFactory.createVideoTrack("VIDEOTRACK", videoSource);



        //本地音頻
        MediaConstraints audioConstraints = new MediaConstraints();
        AudioSource audioSource = peerConnectionFactory.createAudioSource(audioConstraints);
        localAudioTrack = peerConnectionFactory.createAudioTrack("AUDIOTRACK", audioSource);



        List<PeerConnection.IceServer> iceServers = new ArrayList<>();
        iceServers.add(PeerConnection.IceServer.builder("stun:stun.l.google.com:19302").createIceServer());


        rtcConfig = new PeerConnection.RTCConfiguration(iceServers);
        rtcConfig.sdpSemantics = PeerConnection.SdpSemantics.UNIFIED_PLAN; // 現代建議用這個

    }

    public void CreateNewConnection() 
    {

        // 1. 如果舊的 pc 還在，先清理
        if (peerConnection != null) {
             CameraBridge.PrintLog("MultiVRJava : >>> WebRTC CreateNewConnection peerConnection dispose <<<");
            peerConnection.dispose(); 
            peerConnection = null;
        }

    // 2. 重新建立連線實體 (使用原本的 factory)
    peerConnection = peerConnectionFactory.createPeerConnection(
        rtcConfig,
        new PeerConnection.Observer() {
            @Override
            public void onSignalingChange(PeerConnection.SignalingState signalingState) { }

            @Override
            public void onIceConnectionChange(PeerConnection.IceConnectionState iceConnectionState) {

                 // 把狀態名稱印出來，例如 CONNECTED, CHECKING, FAILED
                 CameraBridge.PrintLog("MultiVRJava : ICE Connection State Changed to: " + iceConnectionState.name());

                if (iceConnectionState == PeerConnection.IceConnectionState.CONNECTED) 
                {
                    CameraBridge.PrintLog("MultiVRJava : >>> WebRTC CONNECTED! <<<");
                } 
                else if(iceConnectionState == PeerConnection.IceConnectionState.DISCONNECTED)
                {
                    CameraBridge.PrintLog("MultiVRJava : >>> WebRTC DISCONNECTED! <<<");
                }
                else if (iceConnectionState == PeerConnection.IceConnectionState.FAILED) 
                {
                    CameraBridge.PrintLog("MultiVRJava : >>> WebRTC CONNECTION FAILED! <<<");
                }
            }
            @Override
            public void onIceConnectionReceivingChange(boolean b) { }

            @Override
            public void onIceGatheringChange(PeerConnection.IceGatheringState iceGatheringState) { }

            @Override
            public void onIceCandidate(IceCandidate iceCandidate) {
                // 把 candidate 送給對方

                // ⭐ 這就是綁定的核心位置！
                    // 當 WebRTC 找到路徑時，會自動跑進這裡
                    if (iceCandidate != null) {
                        CameraBridge.PrintLog("MultiVRJava : Generated Local ICE Candidate");
                        
                        // 透過 JNI 傳回 Unreal 並送出 WebSocket
                        CameraBridge.SendLocalIceCandidate(
                            iceCandidate.sdpMid, 
                            iceCandidate.sdpMLineIndex, 
                            iceCandidate.sdp
                        );
                    }

            }

            @Override
            public void onIceCandidatesRemoved(IceCandidate[] iceCandidates) { }

            @Override
            public void onAddStream(MediaStream mediaStream) {

          
                
                 CameraBridge.PrintLog("MultiVRJava : onAddStream - Video Tracks: " + mediaStream.videoTracks.size());
                CameraBridge.PrintLog("MultiVRJava : onAddStream - Audio Tracks: " + mediaStream.audioTracks.size());

                // 1. 處理影像軌道 (傳給 Unreal 渲染)
                if (mediaStream.videoTracks.size() > 0) {
                    VideoTrack remoteVideoTrack = mediaStream.videoTracks.get(0);
                    remoteVideoTrack.setEnabled(true);
                    
                    // 這裡需要把你實作的 VideoSink (用來抓 Frame 的) 掛上去
                    // 範例：remoteVideoTrack.addSink(yourVideoSink);
                }

                // 2. 處理音訊軌道 (由 WebRTC 內部自動路由到 Android 揚聲器)
                if (mediaStream.audioTracks.size() > 0) {
                    AudioTrack remoteAudioTrack = mediaStream.audioTracks.get(0);
                    remoteAudioTrack.setEnabled(true);
                    // 通常 WebRTC 會自動播放音訊，除非你有特殊需求要處理音訊流
                }
             }

            @Override
            public void onRemoveStream(MediaStream mediaStream) { }

            @Override
            public void onDataChannel(DataChannel dataChannel) { }

            @Override
            public void onRenegotiationNeeded() { }

            @Override
            public void onAddTrack(RtpReceiver rtpReceiver, MediaStream[] mediaStreams) 
            {

                // MediaStreamTrack track = rtpReceiver.track();
                // String trackId = track.id();

                // if (track instanceof VideoTrack) {
                //     // // 這是影像軌道
                //     remoteVideoTrack = (VideoTrack) track;
                //     // 你需要把這個 track 掛載到你的 SurfaceViewRenderer 上才能看到畫面
                //     remoteVideoTrack.addSink(frameChecker);

                //     CameraBridge.PrintLog("MultiVRJava : get remote media track! ID = " + trackId);
                    
                // } else if (track instanceof AudioTrack) {
                //     // 這是音訊軌道
                //     remoteAudioTrack = (AudioTrack) track;
                //     // 只要設為 Enabled，WebRTC 的音訊模組就會自動播放
                //     remoteAudioTrack.setEnabled(true);

                //     CameraBridge.PrintLog("MultiVRJava : get remote audio track! ID = " + trackId);
                // }
             }
        }
    );


        // 3. 重新綁定本地軌道 (這步最重要！)
    // peerConnection.addTrack(localVideoTrack);
    // peerConnection.addTrack(localAudioTrack);


    // 定義一個唯一的 Stream ID (標籤)
List<String> streamIds = Collections.singletonList("ARS_STREAM_01");

// 加入影像軌道，並關聯 ID
if (localVideoTrack != null) {
    peerConnection.addTrack(localVideoTrack, streamIds);
    CameraBridge.PrintLog("MultiVRJava : Video Track Added with StreamID");
}

// 加入音訊軌道，並關聯同一個 ID
if (localAudioTrack != null) {
    peerConnection.addTrack(localAudioTrack, streamIds);
    CameraBridge.PrintLog("MultiVRJava : Audio Track Added with StreamID");
}

    capturerObserver.onCapturerStarted(true);

    }

    public void OnGameActivityDestory()
    {
        slamFrames.close();
        slamWorker.shutdown();
            try {
            CameraBridge.PrintLog("MultiVRJava >>> 開始執行全局資源釋放 <<<");

// 先停止採集，斷開硬體連結，這步最安全
        if (surfaceTextureHelper != null) {
            surfaceTextureHelper.stopListening();
        }
        
        // 確保音訊模式一定要歸位，即使後面崩潰了，系統狀態也是對的
        AudioManager audioManager = (AudioManager) ApplicationContext.getSystemService(Context.AUDIO_SERVICE);
        if (audioManager != null) {
            audioManager.setMode(AudioManager.MODE_NORMAL);
            audioManager.abandonAudioFocus(null);
        }



        // 最後才動 WebRTC 核心，並加上非空檢查
        if (peerConnection != null) {
            peerConnection.dispose(); // 注意：dispose 內部會呼叫 close()
            peerConnection = null;
        }

            CameraBridge.PrintLog("MultiVRJava >>> 資源已徹底清理完畢 <<<");
        } catch (Exception e) {
            CameraBridge.PrintLog("MultiVRJava 清理過程中發生異常: " + e.getMessage());
        }
    }







}



