package com.benben.osgnativelib;

/**
 * JNI 桥接：Java 层只负责把 ViewEvent 的调用转发给 native 层的 osgViewer。
 * 每个 OsgView 对应一个 native handle（实际上是 C++ 侧 OsgViewData 的地址）。
 */
public final class OsgNative {

    static {
        System.loadLibrary("osgnativelib");
    }

    private OsgNative() {
    }

    public static native long createView(String viewName);

    public static native void init(long handle, int x, int y, int width, int height);

    public static native void step(long handle);

    public static native void onResume(long handle);

    public static native void onPause(long handle);

    public static native void mouseButtonPressEvent(long handle, float x, float y, int button);

    public static native void mouseButtonReleaseEvent(long handle, float x, float y, int button);

    public static native void mouseMoveEvent(long handle, float x, float y);

    public static native void keyboardDown(long handle, int key);

    public static native void keyboardUp(long handle, int key);

    public static native void setViewFollowMachine(long handle, int flag);

    public static native String pick2(long handle, float x, float y, int selType);

    public static native void releasePick(long handle);

    public static native float upSelectShifting(long handle, float shifting, int offsetType);

    public static native void selectObject(long handle, String data);

    /** 切换显示机型/部件：modelId 机型编号，partId 该类机型下的部件编号（见 native buildPartScene）。 */
    public static native void selectModelPart(long handle, int modelId, int partId);
}
