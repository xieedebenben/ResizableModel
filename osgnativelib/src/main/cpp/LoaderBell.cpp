//
// Created by 10414 on 2026/12/22.
//

#include "LoaderBell.h"

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool LoaderBell::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.bellTop <= 0.0f)    return fail("bellTop must be > 0");
    if (p.bellBottom <= 0.0f) return fail("bellBottom must be > 0");
    if (p.bellT <= 0.0f)      return fail("bellT must be > 0");
    if (p.pinRadius <= 0.0f)  return fail("pinRadius must be > 0");
    return true;
}

osg::ref_ptr<osg::Group> LoaderBell::build(const LoaderBell::Params &p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "LoaderBell", "invalid params: %s", why.c_str());
    }
    // 上端：转斗油缸活塞杆销；下端：拉杆销（原点为中心铰点）
    const osg::Vec3 centerPoint = osg::Vec3(0.0f, 0.0f, 0.0f);
    const osg::Vec3 bellTopPoint = osg::Vec3(0.0f, p.bellTop, 0.0f);
    const osg::Vec3 bellBottomPoint = osg::Vec3(0.0f, -p.bellBottom, 0.0f);
    ModelBuilder mesh;

    const float radius = p.pinRadius;
    const float halfT = p.bellT * 0.5f;
    const float radiusH = p.pinRadius * 0.8f;
    const float halfT2 = p.bellT * 0.5f + 0.001f;
    // 上、中、下两端
    mesh.cylinderX(bellTopPoint.x() - halfT, bellTopPoint.x() + halfT,
                   bellTopPoint.y(), bellTopPoint.z(), radius, p.bodyColor, 24);
    mesh.cylinderX(bellBottomPoint.x() - halfT, bellBottomPoint.x() + halfT,
                   bellBottomPoint.y(), bellBottomPoint.z(), radius, p.bodyColor, 24);
    mesh.cylinderX(centerPoint.x() - halfT, centerPoint.x() + halfT,
                   centerPoint.y(), centerPoint.z(), radius, p.bodyColor, 24);

    // 上、中、下两端销（中心铰点销由 LoaderBoom 的叉板处统一绘制，避免重复）
    mesh.cylinderX(bellTopPoint.x() - halfT2, bellTopPoint.x() + halfT2,
                   bellTopPoint.y(), bellTopPoint.z(), radiusH, p.pinColor, 24);
    mesh.cylinderX(bellBottomPoint.x() - halfT2, bellBottomPoint.x() + halfT2,
                   bellBottomPoint.y(), bellBottomPoint.z(), radiusH, p.pinColor, 24);
    mesh.cylinderX(centerPoint.x() - halfT2, centerPoint.x() + halfT2,
                   centerPoint.y(), centerPoint.z(), radiusH, p.pinColor, 24);

    // 摇臂板：连接上下两销的直板（x 居中于 0，厚 bellT*0.8，板宽 ±radius）
    mesh.plateCentered(osg::Vec3(0.0f, bellTopPoint.y(), bellTopPoint.z() + radius),
                       osg::Vec3(0.0f, bellTopPoint.y(), bellTopPoint.z() - radius),
                       osg::Vec3(0.0f, bellBottomPoint.y(), bellBottomPoint.z() - radius),
                       osg::Vec3(0.0f, bellBottomPoint.y(), bellBottomPoint.z() + radius),
                       p.bellT * 0.9f, p.bodyColor);

    osg::ref_ptr<osg::Group> root = new osg::Group;
    root->addChild(mesh.node());
    return root.release();
}
