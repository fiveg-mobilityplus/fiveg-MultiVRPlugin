package com.multivr;

import com.multivr.CameraViewModelSingle;
import com.multivr.CameraViewModelDouble;

public class CameraBridge {

    private static CameraViewModelSingle ViewModelSingle = null;
    private static CameraViewModelDouble ViewModelDouble = null;
    private static boolean IsSingle = false;

    public static void init(CameraViewModelSingle VMS , CameraViewModelDouble VMB) {
        
        ViewModelSingle = VMS;
        ViewModelDouble = VMB;

        
        //CameraBridge.PrintLog("InitDone!!!");
    }


    //*** Native Func (C++ call Java) */


    // Setup slam type
    public static void SetSlamSystemType(boolean _IsSingle) 
    {
        IsSingle = _IsSingle;
        CameraBridge.PrintLog("Set SlamSystemType Succuess!!! IsSingle : " + IsSingle);
    }

    //Active Camera
    public static void openCameraFromNative() 
    {
       
        CameraBridge.PrintLog("OpenCame222!!!");

        if(IsSingle)
        {
            if (ViewModelSingle != null) 
            {
                
                ViewModelSingle.openCamera();
                
            }
        }
        else
        {
            if (ViewModelDouble != null) 
            {
                
                ViewModelDouble.openCamera();
             
            }
        }

        
    }

    public static void OnGameActivityDestory()
    {


        if(IsSingle)
        {
            ViewModelSingle.OnGameActivityDestory();
        }
        else
        {
            ViewModelDouble.OnGameActivityDestory();
        }

        
    }

    //WebRTC - CreatePeerConnection
     public static void CreatePeerConnection()
     {


        PrintLog("CreatePeerConnection");

        if(IsSingle)
        {
            if (ViewModelSingle != null) 
            {
                ViewModelSingle.CreateNewConnection();
            }
        }
        else
        {
            if (ViewModelDouble != null) 
            {
                ViewModelDouble.CreateNewConnection();
            }
        }


        
     }

    //WebRTC - Calloffer
    public static void CallOffer()
    {
        PrintLog("Java : Calloffer");


        if(IsSingle)
        {
            if (ViewModelSingle != null) 
            {
                ViewModelSingle.OnCallOffer();
            }
        }
        else
        {
            if (ViewModelDouble != null) 
            {
                ViewModelDouble.OnCallOffer();
            }
        }

        
    }

    //WebRTC - OnRemoteOffer
    public static void OnRemoteOffer(String sdp)
    {
        PrintLog("Java : OnRemoteOffer");

        if(IsSingle)
        {
            if (ViewModelSingle != null) 
            {
                ViewModelSingle.OnRemoteOffer(sdp);
            }
        }
        else
        {
            if (ViewModelDouble != null) 
            {
                ViewModelDouble.OnRemoteOffer(sdp);
            }
        }

        
    }

    //WebRTC - OnRemoteAnswer
    public static void OnRemoteAnswer(String sdp)
    {
        PrintLog("Java : OnRemoteAnswer");

        if(IsSingle)
        {
            if (ViewModelSingle != null) 
            {
                ViewModelSingle.OnRemoteAnswer(sdp);
            }
        }
        else
        {
            if (ViewModelDouble != null) 
            {
                ViewModelDouble.OnRemoteAnswer(sdp);
            }
        }

        
    }

    //WebRTC - OnRemoteIceCandidate
    public static void OnRemoteIceCandidate(String sdpMid , int sdpMLineIndex , String candidate)
    {
        PrintLog("Java : OnRemoteIceCandidate");

        if(IsSingle)
        {
            if (ViewModelSingle != null) 
            {
                ViewModelSingle.OnRemoteIceCandidate(sdpMid , sdpMLineIndex , candidate);
            }
        }
        else
        {
            if (ViewModelDouble != null) 
            {
                ViewModelDouble.OnRemoteIceCandidate(sdpMid , sdpMLineIndex , candidate);
            }
        }

        
    }

    public static void CloseWebRTC() 
    {
        PrintLog("Java :Close WebRTC");

        if(IsSingle)
        {
            if (ViewModelSingle != null) 
            {
                ViewModelSingle.CloseWebRTC();
            }
        }
        else
        {
            if (ViewModelDouble != null) 
            {
                ViewModelDouble.CloseWebRTC();
            }
        }

        

    }

    //*** Native Func (Java call C++) */




    //WebRTC - Send offser
    public static native void SendLocalOffer(String sdp);

    //WebRTC - Send answer
    public static native void SendLocalAnswer(String sdp);

    //WebRTC - Send icecandidate
    public static native void SendLocalIceCandidate(String sdpMid , int sdpMLineIndex , String candidate);

    //WebRTC - ReadyCreateConnection
    public static native void OnWebRTCConnectionReady();

    //Debug
    public static native void PrintLog(String msg);

    // 相機↔HMD 外參(Meta LENS_POSE):把實際開啟的那顆相機的外參傳給 native,修正相機位姿→HMD 位姿
    public static native void SetLensPose(float[] translation, float[] rotation);

    
}
