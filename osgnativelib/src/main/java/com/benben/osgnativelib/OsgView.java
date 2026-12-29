package com.benben.osgnativelib;

import android.content.Context;
import android.graphics.PointF;
import android.os.Handler;
import android.util.AttributeSet;
import android.util.Log;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import androidx.annotation.NonNull;

public class OsgView extends BaseEglView implements View.OnTouchListener {

    protected static int PRESSREANGE = 1000;
    protected static int CLICKRANGE = 10;

    public enum moveTypes {NONE, DRAG, MDRAG, ZOOM, ACTUALIZE}

    public enum navType {PRINCIPAL, SECONDARY}  //拖动地图模式，基于车旋转模式

    protected moveTypes mode = moveTypes.NONE;
    protected navType navMode = navType.SECONDARY;

    protected final Handler handler = new Handler();

    protected final PointF oneFingerOrigin = new PointF(0, 0);
    // 记录按下瞬间的坐标：长按和“是否移动”都应以按下点为基准，而不是上一帧坐标。
    protected final PointF downOrigin = new PointF(0, 0);
    protected final long timeOneFinger = 0;
    protected final PointF twoFingerOrigin = new PointF(0, 0);
    protected final long timeTwoFinger = 0;
    protected float distanceOrigin;

    protected boolean hasMove = false; // 屏蔽长按中拖拽

    public enum SelectTypes {NONE, POINTS, LINES, SURFACES, ALL}

    protected SelectTypes currentSelectType = SelectTypes.ALL;

    protected boolean bMapSelect = false;  // 选线开关
    //protected CallbackString onCallbackString = null;

    public OsgView(Context context) {
        super(context);
        setOnTouchListener(this);
    }

    public OsgView(Context context, AttributeSet attrs) {
        super(context, attrs);
        setOnTouchListener(this);
    }

    public OsgView(Context context, boolean translucent, int depth, int stencil) {
        super(context, translucent, depth, stencil);
        setOnTouchListener(this);
    }

    @Override
    public void onResume() {
        super.onResume();
        if (null != mEvent) {
            mEvent.onResume();
        }
        isRunning = true;
    }

    @Override
    public void onPause() {
        if (null != mEvent) {
            mEvent.onPause();
        }
        isRunning = false;
        super.onPause();
    }

    @Override
    public boolean onTouch(View v, @NonNull MotionEvent event) {
        long time_arrival = event.getEventTime();
        int n_points = event.getPointerCount();
        switch (n_points) {
            case 1:
                return handleSinglePointer(event);
            case 2:
                return handleTwoPointer(event);
            default:
                break;
        }

        return true;
    }

    boolean handleSinglePointer(@NonNull MotionEvent event) {
        if (!bUseSinglePointer || mEvent == null)
            return false;

        boolean handled = false;
        int action = event.getAction() & MotionEvent.ACTION_MASK;
        float x = event.getX(0);
        float y = event.getY(0);

        switch (action) {
            case MotionEvent.ACTION_DOWN:
                hasMove = false;
                mode = moveTypes.DRAG;

                oneFingerOrigin.set(x, y);
                downOrigin.set(x, y);

                mEvent.mouseMoveEvent(x, y);
                if (navMode == navType.PRINCIPAL) {
                    // Button numbering is 1 for left mouse button, 2 for middle, 3 for right
                    mEvent.mouseButtonPressEvent(x, y, ViewEvent.MouseButton.MIDDLE);
                } else {
                    mEvent.mouseButtonPressEvent(x, y, ViewEvent.MouseButton.LEFT);
                }

                /* 长按操作：以按下点为基准判断是否有拖拽 */
                handler.postDelayed(() -> {
                    if (!hasMove) {
                        longPressed();
                    }
                }, PRESSREANGE);
                handled = true;
                break;
            case MotionEvent.ACTION_CANCEL:
            case MotionEvent.ACTION_UP:
                if (mode == moveTypes.DRAG) {
                    mEvent.mouseMoveEvent(x, y);
                    if (navMode == navType.PRINCIPAL) {
                        mEvent.mouseButtonReleaseEvent(x, y, ViewEvent.MouseButton.MIDDLE);
                    } else {
                        mEvent.mouseButtonReleaseEvent(x, y, ViewEvent.MouseButton.LEFT);
                    }
                }
                mode = moveTypes.NONE;
                handler.removeCallbacksAndMessages(null);
                handled = true;
                break;
            case MotionEvent.ACTION_MOVE:
                mEvent.mouseMoveEvent(x, y);

                // 用 downOrigin 判断，避免每个小步长都 <2px 时误判为未移动。
                if (Math.abs(x - downOrigin.x) > 2 || Math.abs(y - downOrigin.y) > 2) {
                    hasMove = true;
                }
                if (Math.abs(x - downOrigin.x) > CLICKRANGE
                        || Math.abs(y - downOrigin.y) > CLICKRANGE) {
                    handler.removeCallbacksAndMessages(null);
                }
                oneFingerOrigin.set(x, y);
                handled = true;
                break;
            default:
                // 第二根手指抬起后会收到 ACTION_POINTER_UP（pointerCount==1），
                // 这时模式已由双指逻辑复位，静默忽略即可。
                break;
        }
        return handled;
    }

    boolean handleTwoPointer(@NonNull MotionEvent event){
        if (mEvent == null)
            return false;

        boolean handled = false;
        int action = event.getAction() & MotionEvent.ACTION_MASK;
        switch (action) {
            case MotionEvent.ACTION_POINTER_DOWN:
                //Free previous Action
                switch (mode) {
                    case DRAG:
                        if (navMode == navType.PRINCIPAL)
                            mEvent.mouseButtonReleaseEvent(event.getX(0), event.getY(0), ViewEvent.MouseButton.MIDDLE);
                        else
                            mEvent.mouseButtonReleaseEvent(event.getX(0), event.getY(0), ViewEvent.MouseButton.LEFT);
                        break;
                }
                mode = moveTypes.ZOOM;
                distanceOrigin = sqrDistance(event);
                twoFingerOrigin.x = event.getX(1);
                twoFingerOrigin.y = event.getY(1);
                oneFingerOrigin.x = event.getX(0);
                oneFingerOrigin.y = event.getY(0);

                mEvent.mouseMoveEvent(oneFingerOrigin.x, oneFingerOrigin.y);
                mEvent.mouseButtonPressEvent(oneFingerOrigin.x, oneFingerOrigin.y, ViewEvent.MouseButton.RIGHT);
                Log.i("OsgNative", "mouseButtonPressEvent 3");
                mEvent.mouseMoveEvent(oneFingerOrigin.x, oneFingerOrigin.y);
                handled = true;
                break;
            case MotionEvent.ACTION_MOVE:
                float distance = sqrDistance(event);
                float result = distance - distanceOrigin;
                distanceOrigin = distance;

                if (result > 1 || result < -1) {
                    oneFingerOrigin.y = oneFingerOrigin.y + result;
                    mEvent.mouseMoveEvent(oneFingerOrigin.x, oneFingerOrigin.y);
                    Log.i("OsgNative", "mouseMoveEvent 3");
                }
                handled = true;
                break;
            case MotionEvent.ACTION_POINTER_UP:
            case MotionEvent.ACTION_CANCEL:
            case MotionEvent.ACTION_UP:
                if (mode == moveTypes.ZOOM) {
                    mEvent.mouseButtonReleaseEvent(oneFingerOrigin.x, oneFingerOrigin.y, ViewEvent.MouseButton.RIGHT);
                    Log.i("OsgNative", "mouseButtonReleaseEvent 3");
                }
                mode = moveTypes.NONE;
                handler.removeCallbacksAndMessages(null);
                handled = true;
                break;
            default:
                Log.e(TAG, "2 point Action not captured");
        }
        return handled;
    }
    // view event processing
    @Override
    public boolean onKeyDown(int keyCode, @NonNull KeyEvent event) {
        if (mEvent != null) {
            mEvent.keyboardDown(event.getUnicodeChar());
        }
        return true;
    }

    @Override
    public boolean onKeyUp(int keyCode, @NonNull KeyEvent event) {
        if (mEvent != null) {
            mEvent.keyboardUp(event.getUnicodeChar());
        }
        return true;
    }

    public void setNavMode(navType type) {
        navMode = type;
    }

    public void setCurrentSelectType(SelectTypes type) {
        currentSelectType = type;
    }

    public void keyboardDown(int key) {
        if (mEvent != null) {
            mEvent.keyboardDown(key);
        }
    }

    public void keyboardUp(int key) {
        if (mEvent != null) {
            mEvent.keyboardUp(key);
        }
    }

    protected void longPressed() {
//        if (bMapSelect && onCallbackString != null) {
//            String strRes = mEvent.pick2(oneFingerOrigin.x, oneFingerOrigin.y, currentSelectType.ordinal());
//            onCallbackString.onCall(strRes);
//        }
    }

    public void setBMapSelect(boolean bSelect) {
        this.bMapSelect = bSelect;
        if (!bMapSelect) {
            releasePick();
        }
    }

    public void releasePick() {
        if (mEvent != null) {
            mEvent.releasePick();
        }
    }

//    public void setOnCallbackString(CallbackString onCallbackString) {
//        this.onCallbackString = onCallbackString;
//    }

    public float upSelectShifting(float shifting) {
        return upSelectShifting(shifting, 2);
    }

    public float upSelectShifting(float shifting, int offsetType) {
        if (mEvent != null) {
            return mEvent.upSelectShifting(shifting, offsetType);
        }
        return 0;
    }

    public void selectObject(String data) {
        if (mEvent != null) {
            mEvent.selectObject(data);
        }
    }

    /** 切换显示机型/部件（modelId 机型，partId 部件）。 */
    public void selectModelPart(int modelId, int partId) {
        if (mEvent != null) {
            mEvent.selectModelPart(modelId, partId);
        }
    }

    public void setViewFollowMachine(int flag) {
        if (mEvent != null) {
            mEvent.setViewFollowMachine(flag);
        }
    }
}
