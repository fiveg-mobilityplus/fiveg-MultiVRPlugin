package com.multivr;

import com.multivr.CameraBridge;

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
import androidx.annotation.NonNull;
import androidx.lifecycle.AndroidViewModel;
import androidx.lifecycle.ViewModel;

import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.Collections;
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


public class CameraViewModelSingle{

    private static final CameraViewModelSingle instance = new CameraViewModelSingle();

        public static CameraViewModelSingle getInstance() {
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
    private ImageReader imageReader;
    private HandlerThread imageReaderThread = new HandlerThread("imageReaderThread");
    private Handler imageReaderHandler;

    private CameraDevice camera;
    private CameraCaptureSession cameraSession;
    private HandlerThread cameraThread = new HandlerThread("cameraThread");
    private Handler cameraHandler;

    private Context ApplicationContext;

private static final CameraCharacteristics.Key<Integer> KEY_POSITION =
    new CameraCharacteristics.Key<>("com.meta.extra_metadata.position", Integer.class);

private static final CameraCharacteristics.Key<Integer> KEY_SOURCE =
    new CameraCharacteristics.Key<>("com.meta.extra_metadata.camera_source", Integer.class);


    private final java.util.concurrent.Executor cameraSessionExecutor = Executors.newSingleThreadExecutor();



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

    // public CameraViewModel(@NonNull Application application) {
    //     super(application);
    //     cameraManager = (CameraManager) application.getSystemService(Context.CAMERA_SERVICE);
    //     imageReaderThread.start();
    //     cameraThread.start();
    //     imageReaderHandler = new Handler(imageReaderThread.getLooper());
    //     cameraHandler = new Handler(cameraThread.getLooper());
    // }
    public void InitViewModel(Context context) {
        if (cameraManager != null) return; // 已初始化就略過

        ApplicationContext = context;


    }

    public void init() {

        cameraManager = (CameraManager) ApplicationContext.getSystemService(Context.CAMERA_SERVICE);

        cameraThread.start();
        imageReaderThread.start();

        cameraHandler = new Handler(cameraThread.getLooper());
        imageReaderHandler = new Handler(imageReaderThread.getLooper());

        
        //webrtc
        initGlobalWebRTC();


     





        cameraConfigs.clear();
        logv("Init");

        try {
            for (String cameraId : cameraManager.getCameraIdList()) {
                CameraCharacteristics characteristics = cameraManager.getCameraCharacteristics(cameraId);
                android.util.Size size = characteristics.get(CameraCharacteristics.SENSOR_INFO_PIXEL_ARRAY_SIZE);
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
            }
        } catch (CameraAccessException e) {
            loge(e.getMessage());
        }
    }





    public void openCamera() {
        
        
        init();

        CameraConfig targetConfig = null;
        for (CameraConfig config : cameraConfigs) {
            if (config.position == Position.Right) {
                targetConfig = config;
                break;
            }
        }

        if (targetConfig == null) {
            loge("Invalid Camera Position. Unable to open camera.");
            return;
        }

        // 相機↔HMD 外參:把「實際開啟的這顆相機」的 LENS_POSE 傳給 native,修正相機位姿→HMD 位姿
        if (targetConfig.lensTranslation != null && targetConfig.lensTranslation.length >= 3
            && targetConfig.lensRotation != null && targetConfig.lensRotation.length >= 4) {
            CameraBridge.SetLensPose(targetConfig.lensTranslation, targetConfig.lensRotation);
            CameraBridge.PrintLog("SetLensPose sent for opened cam id=" + targetConfig.id
                + " T=" + java.util.Arrays.toString(targetConfig.lensTranslation));
        } else {
            CameraBridge.PrintLog("SetLensPose skipped: no lens pose for cam id=" + targetConfig.id);
        }


        final CameraConfig finalTargetConfig = targetConfig;

        int desiredWidth = 1280;
        int desiredHeight = 1280;

        imageReader = ImageReader.newInstance(desiredWidth , desiredHeight, ImageFormat.YUV_420_888, IMAGE_BUFFER_SIZE);
        imageReader.setOnImageAvailableListener(reader -> {
            Image image = reader.acquireLatestImage();
            if (image != null) {
                processImage(image);
                image.close();
            }
        }, imageReaderHandler);


        //WebRTC gpu
        // ❶ 建立 OES texture（OpenGL）
        oesTextureId = GlUtil.generateTexture(GLES11Ext.GL_TEXTURE_EXTERNAL_OES);

        // ❷ 建立 SurfaceTexture
        cameraTexture = new SurfaceTexture(oesTextureId);
        cameraTexture.setDefaultBufferSize(desiredWidth, desiredHeight);

        // ❸ 建立 GPU Surface
        gpuSurface = new Surface(cameraTexture);

        try {
            cameraManager.openCamera(targetConfig.id, new CameraDevice.StateCallback() {
                @Override
                public void onOpened(@NonNull CameraDevice camera) {
                    CameraViewModelSingle.this.camera = camera;
                    try {


                        List<OutputConfiguration> outputs = new ArrayList<>();
                        outputs.add(new OutputConfiguration(imageReader.getSurface()));
                        outputs.add(new OutputConfiguration(gpuSurface));  




                        SessionConfiguration config = new SessionConfiguration(
                            SessionConfiguration.SESSION_REGULAR,
                            outputs,
                            cameraSessionExecutor,
                            new CameraCaptureSession.StateCallback() {
                                @Override
                                public void onConfigured(@NonNull CameraCaptureSession session) {
                                    cameraSession = session;
    
                                    CameraBridge.PrintLog("MultiVRJava : OnConfigure");


                                    

                                     cameraTexture.setOnFrameAvailableListener(surfaceTexture -> {
                                        surfaceTextureHelper.getHandler().post(() -> {

                                            //CameraBridge.PrintLog("MultiVRJava : OnFrameAvailableListener");

                                            cameraTexture.updateTexImage();

                                            float[] transformMatrix = new float[16];
                                            cameraTexture.getTransformMatrix(transformMatrix);

                                            android.graphics.Matrix graphicsMatrix = org.webrtc.RendererCommon.convertMatrixToAndroidGraphicsMatrix(transformMatrix);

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

                                  
                                    tryStartPreview(camera, session, 5);

                                }

                                @Override
                                public void onConfigureFailed(@NonNull CameraCaptureSession session) {
                                    loge("Failed to start camera session for camera " + finalTargetConfig.id);
                                    CameraBridge.PrintLog("MultiVRJava : Failed to start camera session for camera");
                                }
                            });
                        camera.createCaptureSession(config);
                    } catch (CameraAccessException e) {
                        loge(e.getMessage());
                        CameraBridge.PrintLog("MultiVRJava : eeeeee");
                    }
                }

                @Override
                public void onDisconnected(@NonNull CameraDevice camera) {
                    logv("Camera " + camera.getId() + " has been disconnected");
                }

                @Override
                public void onClosed(@NonNull CameraDevice camera) {
                    postEvent("Camera stopped");
                }

                @Override
                public void onError(@NonNull CameraDevice camera, int error) {
                    String msg;
                    switch (error) {
                        case ERROR_CAMERA_DEVICE: msg = "Fatal (device)"; break;
                        case ERROR_CAMERA_DISABLED: msg = "Device policy"; break;
                        case ERROR_CAMERA_IN_USE: msg = "Camera in use"; break;
                        case ERROR_CAMERA_SERVICE: msg = "Fatal (service)"; break;
                        case ERROR_MAX_CAMERAS_IN_USE: msg = "Maximum cameras in use"; break;
                        default: msg = "Unknown"; break;
                    }
                    loge("Camera " + camera.getId() + " error: " + msg);
                }
            }, cameraHandler);
        } catch (CameraAccessException e) {
            loge(e.getMessage());
        }
    }

private void tryStartPreview(CameraDevice camera, CameraCaptureSession session , int retry) {
    if (retry <= 0) {
        loge("Failed to start preview after retries.");
        CameraBridge.PrintLog("MultiVRJava : Failed to start preview after retries");
        return;
    }

cameraHandler.postDelayed(() -> {
    // 1. 同時檢查兩個 Surface 是否都準備好了
    if (!imageReader.getSurface().isValid() || gpuSurface == null || !gpuSurface.isValid()) {
        loge("Surfaces not ready, retry...");
        CameraBridge.PrintLog("MultiVRJava : Surfaces not ready, retry...");
        tryStartPreview(camera, session, retry - 1);
        return;
    }

        try {
            CaptureRequest.Builder builder =
                    camera.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW);

            builder.addTarget(imageReader.getSurface());
            builder.addTarget(gpuSurface);
            session.setRepeatingRequest(builder.build(), null, cameraHandler);
            postEvent("Camera session started!");
            CameraBridge.PrintLog("MultiVRJava : Camera session started!");
        } catch (CameraAccessException e) {
            CameraBridge.PrintLog("MultiVRJava : e Surfaces build failed");
            loge(e.getMessage());
        }
    }, 50);
}


    private void processImage(Image image) {
        int width = image.getWidth();
        int height = image.getHeight();


        Image.Plane[] planes = image.getPlanes();

        ByteBuffer yBuffer = planes[0].getBuffer();
        ByteBuffer uBuffer = planes[1].getBuffer();
        ByteBuffer vBuffer = planes[2].getBuffer();

        int yRowStride = planes[0].getRowStride();
        int uRowStride = planes[1].getRowStride();
        int uPixelStride = planes[1].getPixelStride();
        int vRowStride = planes[2].getRowStride();
        int vPixelStride = planes[2].getPixelStride();


        CameraViewModelSingle.SendCameraData(
        yBuffer, yRowStride,
        uBuffer, uRowStride, uPixelStride,
        vBuffer, vRowStride, vPixelStride,
        width, height
    );
    }

    private byte[] yuv420888ToNv21(Image image) {
        int width = image.getWidth();
        int height = image.getHeight();
        int ySize = width * height;
        int uvSize = width * height / 2;
        byte[] nv21 = new byte[ySize + uvSize];

        ByteBuffer yBuffer = image.getPlanes()[0].getBuffer();
        ByteBuffer uBuffer = image.getPlanes()[1].getBuffer();
        ByteBuffer vBuffer = image.getPlanes()[2].getBuffer();

        int yRowStride = image.getPlanes()[0].getRowStride();
        int outputIndex = 0;
        for (int row = 0; row < height; row++) {
            yBuffer.position(row * yRowStride);
            yBuffer.get(nv21, outputIndex, width);
            outputIndex += width;
        }

        int chromaRowStride = image.getPlanes()[1].getRowStride();
        int chromaPixelStride = image.getPlanes()[1].getPixelStride();

        int uvHeight = height / 2;
        int uvWidth = width / 2;
        int uvIndex = ySize;

        for (int row = 0; row < uvHeight; row++) {
            int uRowStart = row * chromaRowStride;
            int vRowStart = row * image.getPlanes()[2].getRowStride();
            for (int col = 0; col < uvWidth; col++) {
                int uIndex = uRowStart + col * chromaPixelStride;
                int vIndex = vRowStart + col * image.getPlanes()[2].getPixelStride();
                nv21[uvIndex++] = vBuffer.get(vIndex);
                nv21[uvIndex++] = uBuffer.get(uIndex);
            }
        }

        return nv21;
    }


    


    private void postEvent(String msg) {
        Log.v(LOG_TAG, msg);
    }

    private void logv(String msg) {
        if (msg != null) Log.v(LOG_TAG, msg);
    }

    private void loge(String msg) {
        if (msg != null) Log.e(LOG_TAG, msg);
    }

    // public static native void SendCameraData(int width, int height, byte[] data);

    public static native void SendCameraData(
    ByteBuffer y, int yStride,
    ByteBuffer u, int uStride, int uPixelStride,
    ByteBuffer v, int vStride, int vPixelStride,
    int width, int height
    );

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
            SendWebRTCImage(
                i420.getDataY(), i420.getStrideY(),
                i420.getDataU(), i420.getStrideU(), 1, // I420 的 PixelStride 通常是 1
                i420.getDataV(), i420.getStrideV(), 1,
                i420.getWidth(),
                i420.getHeight()
            );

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

        // 相機關閉
        if (cameraSession != null) { cameraSession.close(); cameraSession = null; }
        if (camera != null) { camera.close(); camera = null; }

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
