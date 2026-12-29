#include "ExcavatorHydraulicWrist.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec2>

#include "ModelBuilder.h"

bool ExcavatorHydraulicWrist::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.length <= 0.0f) return fail("length must be > 0");
    if (p.housingRadius <= 0.0f || p.housingHeight <= 0.0f)
        return fail("housingRadius / housingHeight must be > 0");
    if (p.housingHeight + 0.16f >= p.length)
        return fail("length too short for housing plus upper/lower clevis");
    if (p.topPinWidth <= 0.0f || p.lowerPinWidth <= 0.0f)
        return fail("topPinWidth / lowerPinWidth must be > 0");
    if (p.plateThickness <= 0.0f || p.pinRadius <= 0.0f)
        return fail("plateThickness / pinRadius must be > 0");
    return true;
}

osg::Group* ExcavatorHydraulicWrist::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "ExcavatorHydraulicWrist",
                            "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float upperH = 0.08f;                 // 上叉耳高度
    const float housingTop = -upperH;           // 回转筒体顶端 Y
    const float housingBottom = housingTop - p.housingHeight;
    const float lowerTop = housingBottom;       // 下叉耳顶端 Y
    const float lowerBottom = -p.length;

    // ---- 上叉耳（两片板，从上销向下接到回转筒体）----
    const float topHalf = p.topPinWidth * 0.5f;
    for (int sx = -1; sx <= 1; sx += 2) {
        const float x = sx * topHalf;
        const float r = p.pinRadius;
        mesh.plateX(std::vector<osg::Vec2>{
                        osg::Vec2(r * 1.3f, r * 1.3f),
                        osg::Vec2(r * 1.3f, -r * 1.3f),
                        osg::Vec2(housingTop, -r * 0.8f),
                        osg::Vec2(housingTop, r * 0.8f)},
                    x - p.plateThickness * 0.5f,
                    x + p.plateThickness * 0.5f, p.bodyColor);
    }

    // ---- 回转筒体（简化为竖直圆柱 + 上法兰）----
    mesh.cylinderY(0.0f, housingBottom, housingTop, 0.0f,
                   p.housingRadius, p.housingColor, 18);
    mesh.cylinderY(0.0f, housingTop - 0.03f, housingTop + 0.02f, 0.0f,
                   p.housingRadius * 1.12f, p.bodyColor, 18);

    // ---- 下快换叉耳（两片板，从回转筒体向下到下销）----
    const float lowerHalf = p.lowerPinWidth * 0.5f;
    for (int sx = -1; sx <= 1; sx += 2) {
        const float x = sx * lowerHalf;
        const float r = p.pinRadius;
        mesh.plateX(std::vector<osg::Vec2>{
                        osg::Vec2(lowerTop, -r * 0.9f),
                        osg::Vec2(lowerTop, r * 0.9f),
                        osg::Vec2(lowerBottom - r * 1.3f, r * 1.3f),
                        osg::Vec2(lowerBottom - r * 1.3f, -r * 1.3f)},
                    x - p.plateThickness * 0.5f,
                    x + p.plateThickness * 0.5f, p.bodyColor);
    }
    // 下叉耳之间的横向连接板
    mesh.box(0.0f, (lowerTop + lowerBottom) * 0.5f, 0.0f,
             p.lowerPinWidth, 0.06f, p.pinRadius * 1.4f, p.bodyColor);

    // ---- 上下销轴 ----
    mesh.cylinderX(-topHalf - p.plateThickness * 0.5f - 0.02f,
                   topHalf + p.plateThickness * 0.5f + 0.02f,
                   0.0f, 0.0f, p.pinRadius, p.pinColor, 16);
    mesh.cylinderX(-lowerHalf - p.plateThickness * 0.5f - 0.02f,
                   lowerHalf + p.plateThickness * 0.5f + 0.02f,
                   lowerBottom, 0.0f, p.pinRadius, p.pinColor, 16);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
