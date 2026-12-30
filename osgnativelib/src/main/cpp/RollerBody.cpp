#include "RollerBody.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "MachinePartUtils.h"
#include "ModelBuilder.h"

bool RollerBody::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.rearWheelRadius <= 0.0f || p.rearWheelWidth <= 0.0f ||
        p.rearWheelTrack <= 0.0f)
        return fail("rearWheelRadius / rearWheelWidth / rearWheelTrack must be > 0");
    if (p.rearWheelSides < 6) return fail("rearWheelSides must not be less than 6");
    if (p.frameFrontZ >= p.frameRearZ)
        return fail("frameFrontZ must be less than frameRearZ");
    if (p.frameWidth <= 0.0f || p.frameTopY <= p.frameBottomY)
        return fail("frameWidth must be > 0 and frameTopY greater than frameBottomY");
    if (p.frameBottomY < p.rearWheelRadius)
        return fail("frameBottomY must not be below rearWheelRadius");
    if (p.cabFrontZ >= p.cabRearZ)
        return fail("cabFrontZ must be less than cabRearZ");
    if (p.cabWidth <= 0.0f || p.cabRoofY <= p.cabFloorY)
        return fail("cabWidth must be > 0 and cabRoofY greater than cabFloorY");
    if (p.hoodFrontZ >= p.hoodRearZ)
        return fail("hoodFrontZ must be less than hoodRearZ");
    if (p.hoodWidth <= 0.0f || p.hoodTopY <= p.frameTopY)
        return fail("hoodWidth must be > 0 and hoodTopY greater than frameTopY");
    if (p.hingeZ >= p.frameFrontZ)
        return fail("hingeZ must be less than frameFrontZ");
    if (p.hingeX <= p.frameWidth * 0.5f)
        return fail("hingeX must be outside frameWidth");
    if (p.pinRadius <= 0.0f) return fail("pinRadius must be > 0");
    return true;
}

osg::Group* RollerBody::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "RollerBody", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float trackHalf = p.rearWheelTrack * 0.5f;
    const float frameMidY = (p.frameBottomY + p.frameTopY) * 0.5f;

    // ---- 后轮 + 后桥 ----
    mesh.cylinderX(-trackHalf, trackHalf, p.rearWheelRadius, p.rearWheelZ,
                   0.10f, p.darkColor, 12);
    for (int sx = -1; sx <= 1; sx += 2) {
        MachinePartUtils::addWheel(mesh, sx * trackHalf, p.rearWheelRadius,
                                   p.rearWheelZ, p.rearWheelRadius,
                                   p.rearWheelWidth, p.darkColor,
                                   p.rimColor, p.rearWheelSides);
        // 后轮挡泥板
        mesh.box(sx * trackHalf, p.rearWheelRadius * 2.0f + 0.06f, p.rearWheelZ,
                 p.rearWheelWidth + 0.14f, 0.06f, p.rearWheelRadius * 2.2f,
                 p.bodyColor);
    }

    // ---- 主车架 ----
    mesh.box(0.0f, frameMidY,
             (p.frameFrontZ + p.frameRearZ) * 0.5f,
             p.frameWidth, p.frameTopY - p.frameBottomY,
             p.frameRearZ - p.frameFrontZ, p.bodyColor);

    // ---- 前转向段：主车架前伸到前叉架横梁 + 铰座销 ----
    mesh.box(0.0f, p.hingeY, (p.frameFrontZ + p.hingeZ) * 0.5f,
             p.frameWidth * 0.8f, p.frameTopY - p.frameBottomY,
             p.frameFrontZ - p.hingeZ, p.bodyColor);
    mesh.box(0.0f, p.hingeY, p.hingeZ,
             2.0f * (p.hingeX + 0.08f), 0.20f, 0.26f, p.darkColor);
    mesh.cylinderX(-(p.hingeX + 0.15f), p.hingeX + 0.15f,
                   p.hingeY, p.hingeZ, p.pinRadius, p.pinColor, 14);

    // ---- 驾驶室 ----
    MachinePartUtils::addCab(mesh, 0.0f, p.cabFloorY, p.cabRoofY,
                             p.cabFrontZ, p.cabRearZ, p.cabWidth,
                             p.bodyColor, p.darkColor, p.glassColor);

    // ---- 机罩（驾驶室后方）----
    mesh.box(0.0f, (p.frameTopY + p.hoodTopY) * 0.5f,
             (p.hoodFrontZ + p.hoodRearZ) * 0.5f,
             p.hoodWidth, p.hoodTopY - p.frameTopY,
             p.hoodRearZ - p.hoodFrontZ, p.bodyColor);
    // 机罩两侧散热格栅
    const float hoodLen = p.hoodRearZ - p.hoodFrontZ;
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int i = 0; i < 4; ++i) {
            const float z = p.hoodFrontZ + hoodLen * (0.28f + 0.15f * i);
            mesh.box(sx * (p.hoodWidth * 0.5f + 0.005f),
                     p.frameTopY + (p.hoodTopY - p.frameTopY) * 0.55f,
                     z, 0.02f, (p.hoodTopY - p.frameTopY) * 0.35f,
                     hoodLen * 0.08f, p.darkColor);
        }
    }

    // ---- 车尾配重块 ----
    mesh.box(0.0f, frameMidY, p.frameRearZ + 0.10f,
             p.hoodWidth + 0.06f, 0.42f, 0.22f, p.darkColor);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
