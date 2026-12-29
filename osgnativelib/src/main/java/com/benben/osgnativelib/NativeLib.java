package com.benben.osgnativelib;

public class NativeLib {

    // Used to load the 'osgnativelib' library on application startup.
    static {
        System.loadLibrary("osgnativelib");
    }

    /**
     * A native method that is implemented by the 'osgnativelib' native library,
     * which is packaged with this application.
     */
    public native String stringFromJNI();
}