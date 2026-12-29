#include "GraderBody.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "MachinePartUtils.h"
#include "ModelBuilder.h"

bool GraderBody::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.frontAxleZ >= p.midAxleZ || p.midAxleZ >= p.rearAxleZ)
        return fail("require frontAxleZ < midAxleZ < rearAxleZ");
    if (p.wheelRadius <= 0.0f || p.wheelWidth <= 0.0f || p.wheelTrack <= 0.0f)
        return fail("wheelRadius / wheelWidth / wheelTrack must be > 0");
    if (p.wheelTrack <= p.frameWidth) return fail("wheelTrack must be greater than frameWidth");
    if (p.wheelSides < 6) return fail("wheelSides must not be less than 6");
    if (p.frameFrontZ >= p.frameRearZ) return fail("frameFrontZ must be less than frameRearZ");
    if (p.frameWidth <= 0.0f || p.frameTopY <= p.frameBottomY)
        return fail("frameWidth must be > 0 and frameTopY greater than frameBottomY");
    if (p.frameBottomY < p.wheelRadius * 0.8f)
        return fail("frameBottomY too low");
    if (p.cabFrontZ >= p.cabRearZ) return fail("cabFrontZ must be less than cabRearZ");
    if (p.cabWidth <= 0.0f || p.cabRoofY <= p.cabFloorY)
        return fail("cabWidth must be > 0 and cabRoofY greater than cabFloorY");
    if (p.hoodFrontZ >= p.hoodRearZ) return fail("hoodFrontZ must be less than hoodRearZ");
    if (p.hoodWidth <= 0.0f || p.hoodTopY <= p.frameTopY)
        return fail("hoodWidth must be > 0 and hoodTopY greater than frameTopY");
    if (p.drawbarFrontZ >= p.frameFrontZ) return fail("drawbarFrontZ must be less than frameFrontZ");
    if (p.circleRadius <= 0.0f) return fail("circleRadius must be > 0");
    return true;
}

osg::Group* GraderBody::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "GraderBody", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    // ---- 六个车轮 + 三根车轴 ----
    const float trackHalf = p.wheelTrack * 0.5f;
    const float axles[3] = {p.frontAxleZ, p.midAxleZ, p.rearAxleZ};
    for (int i = 0; i < 3; ++i) {
        mesh.cylinderX(-trackHalf, trackHalf, p.wheelRadius, axles[i],
                       0.09f, p.darkColor, 10);
        for (int sx = -1; sx <= 1; sx += 2) {
            MachinePartUtils::addWheel(mesh, sx * trackHalf, p.wheelRadius, axles[i],
                                       p.wheelRadius, p.wheelWidth,
                                       p.darkColor, p.rimColor, p.wheelSides);
        }
    }
    // 后串联平衡箱（连接后两轴）
    for (int sx = -1; sx <= 1; sx += 2) {
        mesh.box(sx * trackHalf, p.wheelRadius + 0.05f,
                 (p.midAxleZ + p.rearAxleZ) * 0.5f,
                 p.wheelWidth * 0.75f, 0.24f,
                 p.rearAxleZ - p.midAxleZ + 0.30f, p.darkColor);
    }

    // ---- 主车架 ----
    mesh.box(0.0f, (p.frameBottomY + p.frameTopY) * 0.5f,
             (p.frameFrontZ + p.frameRearZ) * 0.5f,
             p.frameWidth, p.frameTopY - p.frameBottomY,
             p.frameRearZ - p.frameFrontZ, p.bodyColor);

    // ---- 驾驶室 ----
    MachinePartUtils::addCab(mesh, 0.0f, p.cabFloorY, p.cabRoofY,
                             p.cabFrontZ, p.cabRearZ, p.cabWidth,
                             p.bodyColor, p.darkColor, p.glassColor);

    // ---- 发动机罩 ----
    mesh.box(0.0f, (p.frameTopY + p.hoodTopY) * 0.5f,
             (p.hoodFrontZ + p.hoodRearZ) * 0.5f,
             p.hoodWidth, p.hoodTopY - p.frameTopY,
             p.hoodRearZ - p.hoodFrontZ, p.bodyColor);

    // ---- 牵引架（前伸到铲刀安装点）+ 回转圆盘 ----
    std::vector<osg::Vec3> drawbarPath;
    drawbarPath.push_back(osg::Vec3(0.0f, p.frameBottomY, p.frameFrontZ + 0.20f));
    drawbarPath.push_back(osg::Vec3(0.0f, p.drawbarY, p.drawbarFrontZ));
    mesh.beam(drawbarPath, 0.28f, 0.22f, 0.18f, 0.16f, p.bodyColor);
    mesh.cylinderY(0.0f, p.drawbarY - 0.08f, p.drawbarY + 0.08f,
                   p.drawbarFrontZ, p.circleRadius, p.darkColor, 18);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
