#include "GraderBlade.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool GraderBlade::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.width <= 0.0f || p.height <= 0.0f)
        return fail("width / height must be > 0");
    if (p.curvature < 0.0f) return fail("curvature must not be negative");
    if (p.plateThickness <= 0.0f || p.cuttingEdgeHeight <= 0.0f)
        return fail("plateThickness / cuttingEdgeHeight must be > 0");
    if (p.cuttingEdgeHeight >= p.height)
        return fail("cuttingEdgeHeight must be less than height");
    if (p.ribCount < 0) return fail("ribCount must not be negative");
    if (p.mountPinRadius <= 0.0f) return fail("mountPinRadius must be > 0");
    return true;
}

osg::Group* GraderBlade::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "GraderBlade", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float halfH = p.height * 0.5f;
    const float c = p.curvature;

    // ---- 弧形刮板：上下两端向前(-Z)翘，中部凹进 ----
    std::vector<osg::Vec3> path;
    path.push_back(osg::Vec3(0.0f, -halfH, -c));
    path.push_back(osg::Vec3(0.0f, -halfH * 0.35f, -c * 0.25f));
    path.push_back(osg::Vec3(0.0f, halfH * 0.35f, -c * 0.25f));
    path.push_back(osg::Vec3(0.0f, halfH, -c * 0.55f));
    mesh.beam(path, p.width, p.width, p.plateThickness, p.plateThickness, p.bodyColor);

    // ---- 切削刃（下沿前伸的钢刃）----
    mesh.box(0.0f, -halfH - p.cuttingEdgeHeight * 0.35f,
             -c - 0.02f, p.width + 0.04f, p.cuttingEdgeHeight, 0.06f, p.edgeColor);

    // ---- 两端端刃 ----
    for (int sx = -1; sx <= 1; sx += 2) {
        mesh.box(sx * (p.width * 0.5f + 0.02f), 0.0f, -c * 0.45f,
                 0.05f, p.height + 0.06f, 0.16f, p.edgeColor);
    }

    // ---- 背面竖向加强筋 ----
    if (p.ribCount > 0) {
        const float span = p.width * 0.80f;
        for (int i = 0; i < p.ribCount; ++i) {
            const float x = (p.ribCount == 1)
                    ? 0.0f : -span * 0.5f + span * i / (p.ribCount - 1);
            mesh.box(x, 0.0f, 0.07f, 0.06f, p.height * 0.88f, 0.14f, p.bodyColor);
        }
    }

    // ---- 背面中央安装座 + 销轴 ----
    mesh.box(0.0f, 0.0f, 0.18f, 0.42f, 0.28f, 0.18f, p.darkColor);
    mesh.cylinderX(-0.26f, 0.26f, 0.0f, 0.0f, p.mountPinRadius, p.pinColor, 14);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
