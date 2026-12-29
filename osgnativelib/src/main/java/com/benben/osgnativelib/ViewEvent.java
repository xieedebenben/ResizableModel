package com.benben.osgnativelib;

import android.util.Log;

public class ViewEvent {
    public enum MouseButton {
        // Button numbering is 1 for left mouse button, 2 for middle, 3 for right
        LEFT(1),
        MIDDLE(2), //拖动模式
        RIGHT(3); //缩放模式
        private int value;

        private MouseButton(int value) {
            this.value = value;
        }

        public int getValue() {
            return value;
        }
    }

    private String mViewName = "";
    private long mpView = 0;

    public ViewEvent(String viewName) {
        mViewName = viewName == null ? "" : viewName;
    }

    public String viewName() {
        return mViewName;
    }

    public void createView() {
        mpView = OsgNative.createView(mViewName);
        Log.d("ViewEvent", "createView: handle=" + mpView + ", name=" + mViewName);
    }

    public void init(int width, int height) {
        if (mpView != 0) {
            OsgNative.init(mpView, 0, 0, width, height);
        }
    }

    public void step() {
        if (mpView != 0) {
            OsgNative.step(mpView);
        }
    }

    public void onResume() {
        if (mpView != 0) {
            OsgNative.onResume(mpView);
        }
    }

    public void onPause() {
        if (mpView != 0) {
            OsgNative.onPause(mpView);
        }
    }

    public void mouseButtonPressEvent(float x, float y, MouseButton button) {
        if (mpView != 0) {
            OsgNative.mouseButtonPressEvent(mpView, x, y, button.getValue());
        }
        Log.d("Native3DLib", "mouseButtonPressEvent: " + x + "," + y + "," + button + "," + mViewName);
    }

    public void mouseButtonReleaseEvent(float x, float y, MouseButton button) {
        if (mpView != 0) {
            OsgNative.mouseButtonReleaseEvent(mpView, x, y, button.getValue());
        }
        Log.d("Native3DLib", "mouseButtonReleaseEvent: " + x + "," + y + "," + button + "," + mViewName);
    }

    public void mouseMoveEvent(float x, float y) {
        if (mpView != 0) {
            OsgNative.mouseMoveEvent(mpView, x, y);
        }
    }

    public void keyboardDown(int key) {
        if (mpView != 0) {
            OsgNative.keyboardDown(mpView, key);
        }
        Log.d("Native3DLib", "keyboardDown: " + key + "," + mViewName);
    }

    public void keyboardUp(int key) {
        if (mpView != 0) {
            OsgNative.keyboardUp(mpView, key);
        }
        Log.d("Native3DLib", "keyboardUp: " + key + "," + mViewName);
    }

    public void setViewFollowMachine(int flag) {
        if (mpView != 0) {
            OsgNative.setViewFollowMachine(mpView, flag);
        }
    }

    public String pick2(float x, float y, int selType) {
        return mpView != 0 ? OsgNative.pick2(mpView, x, y, selType) : "";
    }

    public void releasePick() {
        if (mpView != 0) {
            OsgNative.releasePick(mpView);
        }
    }

    public float upSelectShifting(float shifting, int offsetType) {
        return mpView != 0 ? OsgNative.upSelectShifting(mpView, shifting, offsetType) : shifting;
    }

    public void selectModelPart(int modelId, int partId) {
        if (mpView != 0) {
            OsgNative.selectModelPart(mpView, modelId, partId);
        }
    }

    public void selectObject(String data) {
        if (mpView != 0) {
            OsgNative.selectObject(mpView, data);
        }
    }
}
