#include "ExcavatorCrawlerBody.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec2>

#include "MachinePartUtils.h"
#include "ModelBuilder.h"

bool ExcavatorCrawlerBody::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
//    if (p.trackLength <= 0.0f || p.trackWidth <= 0.0f || p.trackHeight <= 0.0f)
//        return fail("trackLength / trackWidth / trackHeight must be > 0");
//    if (p.trackGauge <= p.trackWidth) return fail("trackGauge must be greater than trackWidth");
//    if (p.sprocketRadius <= 0.0f || p.sprocketRadius >= p.trackHeight * 0.5f)
//        return fail("sprocketRadius must be within (0, trackHeight/2)");
//    if (p.trackSides < 6) return fail("trackSides must not be less than 6");
//    if (p.platformFrontZ >= p.platformRearZ) return fail("platformFrontZ must be less than platformRearZ");
//    if (p.platformWidth <= 0.0f) return fail("platformWidth must be > 0");
//    if (p.platformTopY <= p.platformBottomY) return fail("platformTopY must be greater than platformBottomY");
//    if (p.platformBottomY < p.trackHeight) return fail("platformBottomY must not be below trackHeight");
//    if (p.slewRadius <= 0.0f) return fail("slewRadius must be > 0");
//    if (p.cabFrontZ >= p.cabRearZ) return fail("cabFrontZ must be less than cabRearZ");
//    if (p.cabWidth <= 0.0f || p.cabRoofY <= p.cabFloorY)
//        return fail("cabWidth must be > 0 and cabRoofY greater than cabFloorY");
//    if (p.hoodFrontZ >= p.hoodRearZ) return fail("hoodFrontZ must be less than hoodRearZ");
//    if (p.hoodTopY <= p.platformTopY) return fail("hoodTopY must be greater than platformTopY");
//    if (p.counterweightRearZ <= p.hoodRearZ) return fail("counterweightRearZ must be greater than hoodRearZ");
//    if (p.counterweightTopY <= p.platformTopY) return fail("counterweightTopY must be greater than platformTopY");
//    if (p.boomFootWidth <= 0.0f || p.pinRadius <= 0.0f)
//        return fail("boomFootWidth / pinRadius must be > 0");
    return true;
}

osg::Group* ExcavatorCrawlerBody::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "ExcavatorCrawlerBody", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

//    // ---- 左右履带 + 履带架横梁 ----
//    const float trackHalf = p.trackGauge * 0.5f;
//    for (int sx = -1; sx <= 1; sx += 2) {
//        MachinePartUtils::addTrack(mesh, sx * trackHalf, 0.0f,
//                                   p.trackLength, p.trackWidth, p.trackHeight,
//                                   p.sprocketRadius, p.darkColor, p.pinColor,
//                                   p.trackSides);
//    }
//    mesh.box(0.0f, p.trackHeight * 0.72f, 0.0f,
//             p.trackGauge - p.trackWidth, 0.30f, 1.30f, p.darkColor);
//
//    // ---- 回转支承 + 上车平台 ----
//    mesh.cylinderY(0.0f, p.platformBottomY - 0.16f, p.platformBottomY + 0.06f,
//                   0.0f, p.slewRadius, p.darkColor, 20);
//    mesh.box(0.0f, (p.platformBottomY + p.platformTopY) * 0.5f,
//             (p.platformFrontZ + p.platformRearZ) * 0.5f,
//             p.platformWidth, p.platformTopY - p.platformBottomY,
//             p.platformRearZ - p.platformFrontZ, p.bodyColor);
//
//    // ---- 驾驶室 ----
//    MachinePartUtils::addCab(mesh, p.cabOffsetX, p.cabFloorY, p.cabRoofY,
//                             p.cabFrontZ, p.cabRearZ, p.cabWidth,
//                             p.bodyColor, p.darkColor, p.glassColor);
//
//    // ---- 机罩 + 后配重 ----
//    mesh.box(0.0f, (p.platformTopY + p.hoodTopY) * 0.5f,
//             (p.hoodFrontZ + p.hoodRearZ) * 0.5f,
//             p.platformWidth * 0.96f, p.hoodTopY - p.platformTopY,
//             p.hoodRearZ - p.hoodFrontZ, p.bodyColor);
//
//    const float cwFront = p.hoodRearZ - 0.05f;
//    const float cwLen = p.counterweightRearZ - cwFront;
//    mesh.box(0.0f, (p.platformTopY + p.counterweightTopY) * 0.5f,
//             cwFront + cwLen * 0.5f,
//             p.platformWidth * 1.02f, p.counterweightTopY - p.platformTopY,
//             cwLen, p.darkColor);
//
//    // ---- 大臂根部双耳支座 + 铰点销 ----
//    const float halfBoom = p.boomFootWidth * 0.5f;
//    const float footBottom = p.platformTopY;
//    const float footTop = p.boomFootY + p.pinRadius * 2.0f;
//    for (int sx = -1; sx <= 1; sx += 2) {
//        mesh.plateX(std::vector<osg::Vec2>{
//                        osg::Vec2(footBottom, p.boomFootZ + 0.20f),
//                        osg::Vec2(footBottom, p.boomFootZ - 0.20f),
//                        osg::Vec2(footTop, p.boomFootZ - 0.15f),
//                        osg::Vec2(footTop, p.boomFootZ + 0.15f)},
//                    sx * halfBoom - 0.04f, sx * halfBoom + 0.04f, p.bodyColor);
//    }
//    mesh.cylinderX(-halfBoom - 0.08f, halfBoom + 0.08f,
//                   p.boomFootY, p.boomFootZ, p.pinRadius, p.pinColor, 16);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
