#include "BulldozerBody.h"

#include <android/log.h>

#include <string>

#include <osg/Group>

#include "MachinePartUtils.h"
#include "ModelBuilder.h"

bool BulldozerBody::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.trackLength <= 0.0f || p.trackWidth <= 0.0f || p.trackHeight <= 0.0f)
        return fail("trackLength / trackWidth / trackHeight must be > 0");
    if (p.trackGauge <= p.trackWidth) return fail("trackGauge must be greater than trackWidth");
    if (p.sprocketRadius <= 0.0f || p.sprocketRadius >= p.trackHeight * 0.5f)
        return fail("sprocketRadius must be within (0, trackHeight/2)");
    if (p.trackSides < 6) return fail("trackSides must not be less than 6");
    if (p.frameFrontZ >= p.frameRearZ) return fail("frameFrontZ must be less than frameRearZ");
    if (p.frameWidth <= 0.0f || p.frameTopY <= p.frameBottomY)
        return fail("frameWidth must be > 0 and frameTopY greater than frameBottomY");
    if (p.frameBottomY < p.trackHeight) return fail("frameBottomY must not be below trackHeight");
    if (p.cabFrontZ >= p.cabRearZ) return fail("cabFrontZ must be less than cabRearZ");
    if (p.cabWidth <= 0.0f || p.cabRoofY <= p.cabFloorY)
        return fail("cabWidth must be > 0 and cabRoofY greater than cabFloorY");
    if (p.hoodFrontZ >= p.hoodRearZ) return fail("hoodFrontZ must be less than hoodRearZ");
    if (p.hoodTopY <= p.frameTopY) return fail("hoodTopY must be greater than frameTopY");
    if (p.counterweightRearZ <= p.frameRearZ)
        return fail("counterweightRearZ must be greater than frameRearZ");
    if (p.pushPinX <= 0.0f || p.pinRadius <= 0.0f)
        return fail("pushPinX / pinRadius must be > 0");
    return true;
}

osg::Group* BulldozerBody::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "BulldozerBody", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    // ---- 左右履带 + 连接横梁 ----
    const float trackHalf = p.trackGauge * 0.5f;
    for (int sx = -1; sx <= 1; sx += 2) {
        MachinePartUtils::addTrack(mesh, sx * trackHalf, 0.0f,
                                   p.trackLength, p.trackWidth, p.trackHeight,
                                   p.sprocketRadius, p.darkColor, p.pinColor,
                                   p.trackSides);
    }
    mesh.box(0.0f, p.trackHeight * 0.72f, 0.0f,
             p.trackGauge - p.trackWidth, 0.30f, 1.40f, p.darkColor);

    // ---- 主车架 ----
    mesh.box(0.0f, (p.frameBottomY + p.frameTopY) * 0.5f,
             (p.frameFrontZ + p.frameRearZ) * 0.5f,
             p.frameWidth, p.frameTopY - p.frameBottomY,
             p.frameRearZ - p.frameFrontZ, p.bodyColor);

    // ---- 驾驶室 ----
    MachinePartUtils::addCab(mesh, p.cabOffsetX, p.cabFloorY, p.cabRoofY,
                             p.cabFrontZ, p.cabRearZ, p.cabWidth,
                             p.bodyColor, p.darkColor, p.glassColor);

    // ---- 发动机罩 + 后配重 ----
    mesh.box(0.0f, (p.frameTopY + p.hoodTopY) * 0.5f,
             (p.hoodFrontZ + p.hoodRearZ) * 0.5f,
             p.frameWidth * 0.92f, p.hoodTopY - p.frameTopY,
             p.hoodRearZ - p.hoodFrontZ, p.bodyColor);
    const float cwLen = p.counterweightRearZ - p.frameRearZ;
    mesh.box(0.0f, (p.frameBottomY + p.frameTopY + 0.35f) * 0.5f,
             p.frameRearZ + cwLen * 0.5f,
             p.frameWidth * 0.98f, p.frameTopY - p.frameBottomY + 0.35f,
             cwLen, p.darkColor);

    // ---- 左右推杆铰座 + 销轴 ----
    for (int sx = -1; sx <= 1; sx += 2) {
        const float x = sx * p.pushPinX;
        mesh.box(x, p.pushPinY - 0.18f, p.pushPinZ + 0.10f,
                 0.20f, 0.42f, 0.32f, p.darkColor);
        mesh.cylinderX(x - 0.16f, x + 0.16f, p.pushPinY, p.pushPinZ,
                       p.pinRadius, p.pinColor, 12);
    }

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
