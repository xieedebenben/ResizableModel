//
// Created by 10414 on 2026/12/22.
//

#include "LoaderLink.h"

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool LoaderLink::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.linkLength <= 0.0f) return fail("linkLength must be > 0");
    if (p.linkT <= 0.0f)      return fail("linkT must be > 0");
    if (p.pinRadius <= 0.0f)  return fail("pinRadius must be > 0");
    if (p.linkLength <= 2.0f * p.pinRadius)
        return fail("linkLength too short: end pins overlap (require linkLength > 2*pinRadius)");
    return true;
}

osg::Group *LoaderLink::build(const LoaderLink::Params &p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "LoaderLink", "invalid params: %s", why.c_str());
    }
    // 一端铰点在原点，另一端在 +Y 方向 linkLength 处
    const osg::Vec3 centerPoint = osg::Vec3(0.0f, 0.0f, 0.0f);
    const osg::Vec3 linkPoint = osg::Vec3(0.0f, p.linkLength, 0.0f);
    ModelBuilder mesh;

    const float radius = p.pinRadius;
    const float halfT = p.linkT * 0.5f;
    const float halfT2 = p.linkT * 0.5f + 0.001f;
    // 两端销
    mesh.cylinderX(centerPoint.x() - halfT, centerPoint.x() + halfT,
                   centerPoint.y(), centerPoint.z(), radius, p.bodyColor, 24);
    mesh.cylinderX(linkPoint.x() - halfT, linkPoint.x() + halfT,
                   linkPoint.y(), linkPoint.z(), radius, p.bodyColor, 24);

    mesh.cylinderX(centerPoint.x() - halfT2, centerPoint.x() + halfT2,
                   centerPoint.y(), centerPoint.z(), radius * 0.8f, p.pinColor, 24);
    mesh.cylinderX(linkPoint.x() - halfT2, linkPoint.x() + halfT2,
                   linkPoint.y(), linkPoint.z(), radius * 0.8f, p.pinColor, 24);

    // 拉杆板：x 以 0 为中面对称（plateCentered 不受顶点绕序影响），厚 linkT*0.8，板宽 ±radius
    mesh.plateCentered(osg::Vec3(linkPoint.x(), linkPoint.y(), linkPoint.z() + radius),
                       osg::Vec3(linkPoint.x(), linkPoint.y(), linkPoint.z() - radius),
                       osg::Vec3(centerPoint.x(), centerPoint.y(), centerPoint.z() - radius),
                       osg::Vec3(centerPoint.x(), centerPoint.y(), centerPoint.z() + radius),
                       p.linkT * 0.9f, p.bodyColor);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
