#include "ExcavatorBoom.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool ExcavatorBoom::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.tipReachZ <= 0.0f || p.tipRiseY <= 0.0f)
        return fail("tipReachZ / tipRiseY must be > 0");
    if (p.archHeight < 0.0f) return fail("archHeight must not be negative");
    if (p.width <= 0.0f || p.plateThickness <= 0.0f || p.sidePlateHeight <= 0.0f)
        return fail("width / plateThickness / sidePlateHeight must be > 0");
    if (2.0f * p.plateThickness >= p.width)
        return fail("plateThickness too large: side plates overlap");
    if (p.pinRadius <= 0.0f || p.crossTubeRadius <= 0.0f)
        return fail("pinRadius / crossTubeRadius must be > 0");
    return true;
}

osg::Group* ExcavatorBoom::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "ExcavatorBoom", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float halfW = p.width * 0.5f;
    const float tip = p.tipReachZ;
    const float rise = p.tipRiseY;

    // 弯折中心线：根部销 -> 中部拱顶 -> 前端销
    const osg::Vec3 mid(0.0f, rise * 0.48f + p.archHeight, -tip * 0.42f);
    std::vector<osg::Vec3> path;
    path.push_back(osg::Vec3(0.0f, 0.0f, 0.0f));
    path.push_back(osg::Vec3(0.0f, rise * 0.20f + p.archHeight * 0.45f, -tip * 0.16f));
    path.push_back(mid);
    path.push_back(osg::Vec3(0.0f, rise * 0.82f + p.archHeight * 0.35f, -tip * 0.72f));
    path.push_back(osg::Vec3(0.0f, rise, -tip));

    // 左右侧板：沿同一条 YZ 折线扫掠矩形截面
    const float h0 = p.sidePlateHeight * 1.15f;
    const float h1 = p.sidePlateHeight * 0.80f;
    for (int sx = -1; sx <= 1; sx += 2) {
        std::vector<osg::Vec3> sidePath;
        for (const auto& pt : path) {
            sidePath.push_back(osg::Vec3(pt.x() + sx * halfW, pt.y(), pt.z()));
        }
        mesh.beam(sidePath, p.plateThickness, p.plateThickness,
                  h0, h1, p.bodyColor);
    }

    // 中部横管（连接左右侧板）
    mesh.cylinderX(-halfW, halfW, mid.y(), mid.z(),
                   p.crossTubeRadius, p.bodyColor, 16);

    // 根部销与前端销
    const float pinReach = halfW + p.plateThickness + 0.03f;
    mesh.cylinderX(-pinReach, pinReach, 0.0f, 0.0f,
                   p.pinRadius, p.pinColor, 16);
    mesh.cylinderX(-pinReach, pinReach, rise, -tip,
                   p.pinRadius, p.pinColor, 16);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
