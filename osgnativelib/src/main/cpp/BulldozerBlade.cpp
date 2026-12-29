#include "BulldozerBlade.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool BulldozerBlade::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.width <= 0.0f || p.height <= 0.0f)
        return fail("width / height must be > 0");
    if (p.curvature < 0.0f) return fail("curvature must not be negative");
    if (p.plateThickness <= 0.0f || p.sideWingWidth < 0.0f ||
        p.cuttingEdgeHeight <= 0.0f)
        return fail("plateThickness / cuttingEdgeHeight must be > 0, sideWingWidth >= 0");
    if (p.cuttingEdgeHeight >= p.height)
        return fail("cuttingEdgeHeight must be less than height");
    if (p.ribCount < 0) return fail("ribCount must not be negative");
    if (p.pushPinSpacing <= 0.0f || p.pushPinSpacing >= p.width)
        return fail("pushPinSpacing must be within (0, width)");
    if (p.mountPinRadius <= 0.0f) return fail("mountPinRadius must be > 0");
    return true;
}

osg::Group* BulldozerBlade::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "BulldozerBlade", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float h = p.height;
    const float c = p.curvature;

    // ---- 弧形推板：下沿切削刃前伸，中部凹进，上沿带前倾挡檐 ----
    std::vector<osg::Vec3> path;
    path.push_back(osg::Vec3(0.0f, -h * 0.55f, -c));
    path.push_back(osg::Vec3(0.0f, -h * 0.15f, -c * 0.20f));
    path.push_back(osg::Vec3(0.0f, h * 0.25f, 0.0f));
    path.push_back(osg::Vec3(0.0f, h * 0.55f, -c * 0.15f));
    mesh.beam(path, p.width, p.width, p.plateThickness, p.plateThickness, p.bodyColor);

    // ---- 下沿切削刃 ----
    mesh.box(0.0f, -h * 0.55f - p.cuttingEdgeHeight * 0.35f,
             -c - 0.03f, p.width + 0.04f, p.cuttingEdgeHeight, 0.07f, p.edgeColor);

    // ---- 两侧挡板（侧翼）----
    for (int sx = -1; sx <= 1; sx += 2) {
        mesh.box(sx * (p.width * 0.5f + p.sideWingWidth * 0.5f),
                 0.0f, -c * 0.45f,
                 p.sideWingWidth, h * 1.05f, c * 0.85f + 0.10f, p.bodyColor);
    }

    // ---- 背面竖向加强筋 ----
    if (p.ribCount > 0) {
        const float span = p.width * 0.82f;
        for (int i = 0; i < p.ribCount; ++i) {
            const float x = (p.ribCount == 1)
                    ? 0.0f : -span * 0.5f + span * i / (p.ribCount - 1);
            mesh.box(x, 0.0f, 0.10f, 0.08f, h * 0.88f, 0.18f, p.bodyColor);
        }
    }

    // ---- 背面左右推杆耳座 + 销轴 ----
    const float pinHalf = p.pushPinSpacing * 0.5f;
    for (int sx = -1; sx <= 1; sx += 2) {
        const float x = sx * pinHalf;
        mesh.box(x, 0.0f, 0.22f, 0.22f, 0.32f, 0.22f, p.darkColor);
        mesh.cylinderX(x - 0.17f, x + 0.17f, 0.0f, 0.24f,
                       p.mountPinRadius, p.pinColor, 12);
    }

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
