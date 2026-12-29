#include "ExcavatorTiltWrist.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec2>

#include "ModelBuilder.h"

bool ExcavatorTiltWrist::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.length <= 0.0f) return fail("length must be > 0");
    if (p.tiltPivotY >= -p.tiltPinRadius * 1.3f ||
        p.tiltPivotY <= -p.length - (p.tiltPinRadius + p.pinRadius) * 1.3f)
        return fail("tiltPivotY must lie between the upper and lower pins");
    if (p.width <= 0.0f || p.plateThickness <= 0.0f)
        return fail("width / plateThickness must be > 0");
    if (2.0f * p.plateThickness >= p.width)
        return fail("plateThickness too large: side plates overlap");
    if (p.pinRadius <= 0.0f || p.tiltPinRadius <= 0.0f)
        return fail("pinRadius / tiltPinRadius must be > 0");
    return true;
}

osg::Group* ExcavatorTiltWrist::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "ExcavatorTiltWrist",
                            "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float halfW = p.width * 0.5f;
    const float r = p.pinRadius;

    const float tiltR = p.tiltPinRadius;
    const float upperBottom = p.tiltPivotY - tiltR * 1.3f;
    const float lowerTop = p.tiltPivotY + tiltR * 1.3f;
    for (int sx = -1; sx <= 1; sx += 2) {
        const float x = sx * halfW;
        // 上叉耳：上销 -> 倾转销（plateX 顶点为 (y, z)）
        mesh.plateX(std::vector<osg::Vec2>{
                        osg::Vec2(r * 1.3f, r * 1.3f),
                        osg::Vec2(r * 1.3f, -r * 1.3f),
                        osg::Vec2(upperBottom, -tiltR * 1.1f),
                        osg::Vec2(upperBottom, tiltR * 1.1f)},
                    x - p.plateThickness * 0.5f,
                    x + p.plateThickness * 0.5f, p.bodyColor);
        // 下叉耳：倾转销 -> 下销
        mesh.plateX(std::vector<osg::Vec2>{
                        osg::Vec2(lowerTop, -tiltR * 1.1f),
                        osg::Vec2(lowerTop, tiltR * 1.1f),
                        osg::Vec2(-p.length - r * 1.3f, r * 1.3f),
                        osg::Vec2(-p.length - r * 1.3f, -r * 1.3f)},
                    x - p.plateThickness * 0.5f,
                    x + p.plateThickness * 0.5f, p.bodyColor);
    }

    // 下叉耳横向连板
    mesh.box(0.0f, (p.tiltPivotY - p.length) * 0.5f, 0.0f,
             p.width, 0.06f, r * 1.4f, p.bodyColor);

    // 上销、中间倾转销、下销
    const float pinReach = halfW + p.plateThickness * 0.5f + 0.02f;
    mesh.cylinderX(-pinReach, pinReach, 0.0f, 0.0f,
                   r, p.pinColor, 16);
    mesh.cylinderX(-pinReach, pinReach, p.tiltPivotY, 0.0f,
                   p.tiltPinRadius, p.pinColor, 16);
    mesh.cylinderX(-pinReach, pinReach, -p.length, 0.0f,
                   r, p.pinColor, 16);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
