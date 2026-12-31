#include <jni.h>
#include <android/log.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <mutex>
#include <string>

#include <osg/Array>
#include <osg/BoundingSphere>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/GL>
#include <osg/Group>
#include <osg/Math>
#include <osg/Matrix>
#include <osg/MatrixTransform>
#include <osg/Node>
#include <osg/StateSet>
#include <osg/Vec3>
#include <osg/Vec4>
#include <osg/Timer>
#include <osg/Viewport>
#include <osgDB/ReadFile>
#include <osgDB/Registry>
#include <osgGA/EventQueue>
#include <osgGA/TrackballManipulator>
#include <osgViewer/Viewer>
#include <osgViewer/ViewerBase>

#include "LoaderBucket.h"
#include "LoaderBoom.h"
#include "LoaderBell.h"
#include "LoaderLink.h"
#include "LoaderBody.h"
#include "GnssAntenna.h"
#include "ExcavatorCrawlerBody.h"
#include "ExcavatorBoom.h"
#include "ExcavatorStick.h"
#include "ExcavatorHydraulicWrist.h"
#include "ExcavatorTiltWrist.h"
#include "ExcavatorBucket.h"
#include "GraderBody.h"
#include "GraderBlade.h"
#include "BulldozerBody.h"
#include "BulldozerPushArm.h"
#include "BulldozerBlade.h"
#include "RollerBody.h"
#include "RollerDrum.h"
#include "MachineAssembly.h"

// OSG 为静态库编译：需要显式注册 OBJ 模型读取插件（libosgdb_obj.a）
USE_OSGPLUGIN(obj)

#define LOG_TAG "OsgNative"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace {

struct OsgViewData {
    std::string name;
    osg::ref_ptr<osgViewer::Viewer> viewer;
    int width = 0;
    int height = 0;
    bool paused = false;
    //LoaderBoom* arm = nullptr;              // 大臂/铲斗动态模型（归场景所有）
    osg::Timer_t lastFrameTick = 0;        // 上一帧时间戳，用于推进动画
    int modelId = 0;                       // 当前机型（与 Java 层 MODEL_NAMES 下标一致）
    int partId = 0;                        // 当前部件（与 Java 层 PART_NAMES[modelId] 下标一致）
    // UI 线程调用 selectModelPart 时先写入 pending，由 GL 线程在 step() 中统一切换场景，
    // 避免跨线程改 osgViewer 场景图。
    std::atomic<int> pendingModel{-1};
    std::atomic<int> pendingPart{0};
};

std::mutex gViewsMutex;
std::map<jlong, OsgViewData*> gViews;

OsgViewData* getView(jlong handle) {
    std::lock_guard<std::mutex> lock(gViewsMutex);
    auto it = gViews.find(handle);
    return it == gViews.end() ? nullptr : it->second;
}

osg::Node* createGroundPlane() {
    osg::ref_ptr<osg::Group> ground = new osg::Group;
    const float S = 13.0f;
    const float Y = -0.03f;  // 略低于铲斗最低点，避免共面闪烁

    // 地板：两个三角形拼成大平面
    osg::ref_ptr<osg::Vec3Array> fv = new osg::Vec3Array;
    fv->push_back(osg::Vec3(-S, Y, -S));
    fv->push_back(osg::Vec3( S, Y, -S));
    fv->push_back(osg::Vec3( S, Y,  S));
    fv->push_back(osg::Vec3(-S, Y, -S));
    fv->push_back(osg::Vec3( S, Y,  S));
    fv->push_back(osg::Vec3(-S, Y,  S));
    osg::ref_ptr<osg::Vec4Array> fc = new osg::Vec4Array;
    fc->push_back(osg::Vec4(0.34f, 0.27f, 0.18f, 1.0f));
    osg::ref_ptr<osg::Geometry> floor = new osg::Geometry;
    floor->setVertexArray(fv.get());
    floor->setColorArray(fc.get(), osg::Array::BIND_OVERALL);
    floor->addPrimitiveSet(new osg::DrawArrays(GL_TRIANGLES, 0, 6));
    osg::ref_ptr<osg::Geode> floorNode = new osg::Geode;
    floorNode->addDrawable(floor.get());
    ground->addChild(floorNode.get());

    // 参考网格线
    osg::ref_ptr<osg::Vec3Array> gv = new osg::Vec3Array;
    const float step = 0.5f;
    for (float x = -S; x <= S + 0.01f; x += step) {
        gv->push_back(osg::Vec3(x, Y, -S));
        gv->push_back(osg::Vec3(x, Y,  S));
    }
    for (float z = -S; z <= S + 0.01f; z += step) {
        gv->push_back(osg::Vec3(-S, Y, z));
        gv->push_back(osg::Vec3( S, Y, z));
    }
    osg::ref_ptr<osg::Vec4Array> gc = new osg::Vec4Array;
    gc->push_back(osg::Vec4(0.37f, 0.30f, 0.21f, 1.0f));
    osg::ref_ptr<osg::Geometry> grid = new osg::Geometry;
    grid->setVertexArray(gv.get());
    grid->setColorArray(gc.get(), osg::Array::BIND_OVERALL);
    grid->addPrimitiveSet(new osg::DrawArrays(GL_LINES, 0,
                                              static_cast<GLsizei>(gv->size())));
    osg::ref_ptr<osg::Geode> gridNode = new osg::Geode;
    gridNode->addDrawable(grid.get());
    ground->addChild(gridNode.get());

    return ground.release();
}

// ---------------------------------------------------------------------------
// 机型 / 部件枚举（与 Java 层 MainActivity 的 MODEL_NAMES / PART_NAMES 顺序一致）
// ---------------------------------------------------------------------------
enum MachineId {
    MACHINE_LOADER = 0,      // 装载机
    MACHINE_EXCAVATOR = 1,   // 挖掘机
    MACHINE_GRADER = 2,      // 平地机
    MACHINE_BULLDOZER = 3,   // 推土机
    MACHINE_ROLLER = 4,      // 压路机
    MACHINE_GNSS = 5,        // GNSS 天线
};

/** 按 机型 + 部件 编号单独构建对应的参数化部件模型（只含一个部件）。 */
osg::Node* buildPartScene(int modelId, int partId) {
    switch (modelId) {
        case MACHINE_LOADER:            // 装载机
            switch (partId) {
                case 0: { LoaderBody::Params p;   return LoaderBody::build(p); }
                case 1: { LoaderBoom::Params p;   return LoaderBoom::build(p); }
                case 2: { LoaderBell::Params p;   return LoaderBell::build(p); }
                case 3: { LoaderLink::Params p;   return LoaderLink::build(p); }
                case 4: { LoaderBucket::Params p; return LoaderBucket::build(p); }
                default: break;
            }
            break;
        case MACHINE_EXCAVATOR:         // 挖掘机
            switch (partId) {
                case 0: { ExcavatorCrawlerBody::Params p;           return ExcavatorCrawlerBody::build(p); }
                case 1: { ExcavatorBoom::Params p;           return ExcavatorBoom::build(p); }
                case 2: { ExcavatorStick::Params p;          return ExcavatorStick::build(p); }
                case 3: { ExcavatorHydraulicWrist::Params p; return ExcavatorHydraulicWrist::build(p); }
                case 4: { ExcavatorTiltWrist::Params p;      return ExcavatorTiltWrist::build(p); }
                case 5: { ExcavatorBucket::Params p;         return ExcavatorBucket::build(p); }
                case 6: return MachineAssembly::buildExcavator();   // 整机预览
                default: break;
            }
            break;
        case MACHINE_GRADER:            // 平地机
            switch (partId) {
                case 0: { GraderBody::Params p;  return GraderBody::build(p); }
                case 1: { GraderBlade::Params p; return GraderBlade::build(p); }
                case 2: return MachineAssembly::buildGrader();      // 整机预览
                default: break;
            }
            break;
        case MACHINE_BULLDOZER:         // 推土机
            switch (partId) {
                case 0: { BulldozerBody::Params p;    return BulldozerBody::build(p); }
                case 1: { BulldozerPushArm::Params p; return BulldozerPushArm::build(p); }
                case 2: { BulldozerBlade::Params p;   return BulldozerBlade::build(p); }
                case 3: return MachineAssembly::buildBulldozer();   // 整机预览
                default: break;
            }
            break;
        case MACHINE_ROLLER:            // 压路机
            switch (partId) {
                case 0: { RollerBody::Params p; return RollerBody::build(p); }
                case 1: { RollerArm::Params p; return RollerArm::build(p); }
                case 2: { RollerDrum::Params p; return RollerDrum::build(p); }
                case 3: return MachineAssembly::buildRoller();      // 整机预览
                default: break;
            }
            break;
        case MACHINE_GNSS:              // GNSS 天线
            { GnssAntenna::Params p; return GnssAntenna::build(p); }
        default:
            break;
    }
    // 未知编号兜底：显示装载机车身
    { LoaderBody::Params p; return LoaderBody::build(p); }
}

/**
 * 按当前场景节点的包围球自动取景：相机放在左前上方 3/4 视角，
 * 距离保证整个部件完整落在视锥内（横向/纵向视场取较小者）。
 */
void frameScene(osgViewer::Viewer* viewer, osg::Node* scene, int width, int height) {
    if (!viewer || !scene) return;
    osg::BoundingSphere bs = scene->getBound();
    const osg::Vec3d center = bs.valid() ? osg::Vec3d(bs.center()) : osg::Vec3d(0.0, 0.0, 0.0);
    double radius = bs.valid() ? static_cast<double>(bs.radius()) : 1.0;
    if (radius < 0.05) radius = 0.05;

    const double fovY = osg::DegreesToRadians(40.0);
    const double aspect = (width > 0 && height > 0)
            ? static_cast<double>(width) / static_cast<double>(height) : 2.0;
    const double fovX = 2.0 * std::atan(std::tan(fovY * 0.5) * aspect);
    const double halfAngle = std::min(fovY, fovX) * 0.5;
    const double dist = radius / std::sin(halfAngle) * 1.12;   // 留 12% 边距

    // 左前上方 3/4 视角（与参考图一致）
    osg::Vec3d dir(-0.62, 0.42, -0.66);
    dir.normalize();
    const osg::Vec3d eye = center + dir * dist;

    osgGA::TrackballManipulator* manip =
            dynamic_cast<osgGA::TrackballManipulator*>(viewer->getCameraManipulator());
    if (manip) {
        manip->setHomePosition(eye, center, osg::Vec3d(0.0, 1.0, 0.0), false);
    }
    viewer->home();   // 立即归位到新视角
}

/** 在 GL 线程中执行待处理的部件切换请求。 */
void applyPendingPart(OsgViewData* data) {
    const int pm = data->pendingModel.exchange(-1);
    if (pm < 0 || !data->viewer.valid()) return;
    data->modelId = pm;
    data->partId = data->pendingPart.exchange(0);
    osg::Node* scene = buildPartScene(data->modelId, data->partId);
    data->viewer->setSceneData(scene);
    frameScene(data->viewer.get(), scene, data->width, data->height);
    LOGI("selectPart: model=%d part=%d", data->modelId, data->partId);
}

void configureGlesState(osgViewer::Viewer* viewer) {
    osgViewer::Viewer::Windows windows;
    viewer->getWindows(windows);
    for (osgViewer::Viewer::Windows::iterator it = windows.begin(); it != windows.end(); ++it) {
        osg::State* state = (*it)->getState();
        if (state) {
            state->setUseModelViewAndProjectionUniforms(true);
            state->setUseVertexAttributeAliasing(true);
        }
    }
}

void initView(OsgViewData* data, int x, int y, int width, int height) {
    if (width <= 0 || height <= 0) {
        LOGE("initView ignored invalid size %dx%d", width, height);
        return;
    }

    if (data->viewer.valid()) {
        data->viewer->getEventQueue()->windowResize(x, y, width, height);
        data->viewer->getCamera()->setViewport(new osg::Viewport(0, 0, width, height));
        data->viewer->getCamera()->setProjectionMatrixAsPerspective(
            40.0f, static_cast<float>(width) / static_cast<float>(height), 1.0f, 10000.0f);
        data->width = width;
        data->height = height;
        return;
    }

    osg::ref_ptr<osgViewer::Viewer> viewer = new osgViewer::Viewer;
    osgViewer::GraphicsWindowEmbedded* window =
        viewer->setUpViewerAsEmbeddedInWindow(x, y, width, height);
    viewer->getEventQueue()->setGraphicsContext(window);
    viewer->getEventQueue()->syncWindowRectangleWithGraphicsContext();
    // Android 上必须用单线程模型，渲染由 GLSurfaceView 的 GL 线程驱动。
    viewer->setThreadingModel(osgViewer::ViewerBase::SingleThreaded);

    // 根据当前 机型/部件 编号构建只含一个部件的场景
    osg::ref_ptr<osg::Node> scene = buildPartScene(data->modelId, data->partId);
    viewer->setSceneData(scene.get());

    osgGA::TrackballManipulator* manipulator = new osgGA::TrackballManipulator;
    // 关闭"甩动惯性"：松手后视角立即停止，不会因惯性继续旋转。
    manipulator->setAllowThrow(false);
    viewer->setCameraManipulator(manipulator);

    viewer->getCamera()->setViewport(new osg::Viewport(0, 0, width, height));
    viewer->getCamera()->setProjectionMatrixAsPerspective(
        40.0f, static_cast<float>(width) / static_cast<float>(height), 1.0f, 10000.0f);
    viewer->getCamera()->setClearColor(osg::Vec4(0.88f, 0.90f, 0.93f, 1.0f));
    viewer->realize();

    // 必须在 realize() 之后再归位：此时相机与嵌入窗口的视口才最终确定，
    // 否则 home 姿态会被首帧的视口/投影更新覆盖，导致每次启动视角不一致。
    // 按当前部件的包围球自动取景。
    frameScene(viewer.get(), scene.get(), width, height);

    configureGlesState(viewer.get());

    data->lastFrameTick = osg::Timer::instance()->tick();

    data->viewer = viewer;
    data->width = width;
    data->height = height;
    LOGI("view '%s' initialized %dx%d", data->name.c_str(), width, height);
}

}  // namespace

extern "C" {

JNIEXPORT jstring JNICALL
Java_com_benben_osgnativelib_NativeLib_stringFromJNI(JNIEnv* env, jobject) {
    return env->NewStringUTF("Hello from C++");
}

JNIEXPORT jlong JNICALL
Java_com_benben_osgnativelib_OsgNative_createView(JNIEnv* env, jclass, jstring jname) {
    OsgViewData* data = new OsgViewData();
    if (jname) {
        const char* name = env->GetStringUTFChars(jname, nullptr);
        if (name) {
            data->name = name;
            env->ReleaseStringUTFChars(jname, name);
        }
    }
    jlong handle = reinterpret_cast<jlong>(data);
    {
        std::lock_guard<std::mutex> lock(gViewsMutex);
        gViews[handle] = data;
    }
    LOGI("view created: %s", data->name.c_str());
    return handle;
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_init(JNIEnv*, jclass, jlong handle,
                                            jint x, jint y, jint width, jint height) {
    OsgViewData* data = getView(handle);
    if (data) {
        initView(data, x, y, width, height);
    }
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_step(JNIEnv*, jclass, jlong handle) {
    OsgViewData* data = getView(handle);
    if (!data || !data->viewer.valid() || data->paused) {
        return;
    }
    // 处理 UI 线程提交的机型/部件切换请求（在 GL 线程里安全地替换场景）
    applyPendingPart(data);
    const osg::Timer_t now = osg::Timer::instance()->tick();
    const double dt = osg::Timer::instance()->delta_s(data->lastFrameTick, now);
    // data->lastFrameTick = now;
    // if (data->arm) {
    //     data->arm->advance(static_cast<float>(dt));
    // }
    data->viewer->frame();
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_onResume(JNIEnv*, jclass, jlong handle) {
    OsgViewData* data = getView(handle);
    if (data) {
        data->paused = false;
    }
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_onPause(JNIEnv*, jclass, jlong handle) {
    OsgViewData* data = getView(handle);
    if (data) {
        data->paused = true;
    }
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_mouseButtonPressEvent(JNIEnv*, jclass, jlong handle,
                                                             jfloat x, jfloat y, jint button) {
    OsgViewData* data = getView(handle);
    if (data && data->viewer.valid()) {
        data->viewer->getEventQueue()->mouseButtonPress(x, y, button);
    }
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_mouseButtonReleaseEvent(JNIEnv*, jclass, jlong handle,
                                                               jfloat x, jfloat y, jint button) {
    OsgViewData* data = getView(handle);
    if (data && data->viewer.valid()) {
        data->viewer->getEventQueue()->mouseButtonRelease(x, y, button);
    }
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_mouseMoveEvent(JNIEnv*, jclass, jlong handle,
                                                      jfloat x, jfloat y) {
    OsgViewData* data = getView(handle);
    if (data && data->viewer.valid()) {
        data->viewer->getEventQueue()->mouseMotion(x, y);
    }
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_keyboardDown(JNIEnv*, jclass, jlong handle, jint key) {
    OsgViewData* data = getView(handle);
    if (data && data->viewer.valid()) {
        data->viewer->getEventQueue()->keyPress(key);
    }
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_keyboardUp(JNIEnv*, jclass, jlong handle, jint key) {
    OsgViewData* data = getView(handle);
    if (data && data->viewer.valid()) {
        data->viewer->getEventQueue()->keyRelease(key);
    }
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_setViewFollowMachine(JNIEnv*, jclass, jlong, jint) {
    // 预留接口：当前 Demo 使用 TrackballManipulator，无需切换跟随模式。
}

JNIEXPORT jstring JNICALL
Java_com_benben_osgnativelib_OsgNative_pick2(JNIEnv* env, jclass, jlong,
                                             jfloat, jfloat, jint) {
    return env->NewStringUTF("");
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_releasePick(JNIEnv*, jclass, jlong) {
    // 预留接口：当前 Demo 没有高亮拾取状态。
}

JNIEXPORT jfloat JNICALL
Java_com_benben_osgnativelib_OsgNative_upSelectShifting(JNIEnv*, jclass, jlong,
                                                        jfloat shifting, jint) {
    return shifting;
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_selectObject(JNIEnv*, jclass, jlong, jstring) {
    // 预留接口。
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_selectModelPart(JNIEnv*, jclass, jlong handle,
                                                       jint modelId, jint partId) {
    OsgViewData* data = getView(handle);
    if (!data) return;
    const int m = modelId < 0 ? 0 : modelId;
    const int p = partId < 0 ? 0 : partId;
    if (!data->viewer.valid()) {
        // 视图尚未初始化：直接记下选择，initView 时会按它构建场景
        data->modelId = m;
        data->partId = p;
        return;
    }
    // 先写 part 再写 model：model 的 exchange 作为"请求就绪"标志
    data->pendingPart.store(p);
    data->pendingModel.store(m);
}

}  // extern "C"
