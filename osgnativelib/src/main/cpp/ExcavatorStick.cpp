#include "ExcavatorStick.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool ExcavatorStick::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.tipReachZ <= 0.0f || p.tipDropY <= 0.0f)
        return fail("tipReachZ / tipDropY must be > 0");
    if (p.width <= 0.0f || p.plateThickness <= 0.0f || p.sidePlateHeight <= 0.0f)
        return fail("width / plateThickness / sidePlateHeight must be > 0");
    if (2.0f * p.plateThickness >= p.width)
        return fail("plateThickness too large: side plates overlap");
    if (p.pinRadius <= 0.0f || p.crossTubeRadius <= 0.0f)
        return fail("pinRadius / crossTubeRadius must be > 0");
    return true;
}

osg::Group* ExcavatorStick::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "ExcavatorStick", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float halfW = p.width * 0.5f;
    const float tipY = -p.tipDropY;
    const float tipZ = -p.tipReachZ;
    const float midY = tipY * 0.5f;
    const float midZ = tipZ * 0.5f;

    // 左右侧板：从后端销到前端销的直线箱形梁，截面略微收窄
    for (int sx = -1; sx <= 1; sx += 2) {
        const float x = sx * halfW;
        std::vector<osg::Vec3> path;
        path.push_back(osg::Vec3(x, 0.0f, 0.0f));
        path.push_back(osg::Vec3(x, midY, midZ));
        path.push_back(osg::Vec3(x, tipY, tipZ));
        mesh.beam(path, p.plateThickness, p.plateThickness,
                  p.sidePlateHeight, p.sidePlateHeight * 0.75f, p.bodyColor);
    }

    // 中部横管
    mesh.cylinderX(-halfW, halfW, midY, midZ,
                   p.crossTubeRadius, p.bodyColor, 14);

    // 两端销轴
    const float pinReach = halfW + p.plateThickness + 0.03f;
    mesh.cylinderX(-pinReach, pinReach, 0.0f, 0.0f,
                   p.pinRadius, p.pinColor, 16);
    mesh.cylinderX(-pinReach, pinReach, tipY, tipZ,
                   p.pinRadius, p.pinColor, 16);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
