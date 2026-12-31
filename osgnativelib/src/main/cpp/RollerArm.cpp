//
// Created by 10414 on 2026/12/31.
//

#include "RollerArm.h"
#include <android/log.h>

#include <cmath>
#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec2>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool RollerArm::checkParams(const RollerArm::Params &p, std::string *reason) {
    return true;
}

osg::Group *RollerArm::build(const RollerArm::Params &p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "RollerArm", "invalid params: %s", why.c_str());
    }

    float linkRadius = (p.length - p.radius - p.thickness * 2) * 0.5f;
    osg::Vec3 upLinkCenter = osg::Vec3(0.0f, 0.0f, p.radius * 0.2);
    const float pinHalfW = p.width * 0.5f + p.thickness * 2.0f + 0.001f;

    const float drumCenter = (linkRadius + p.thickness) * 2.0f + p.radius;
    const float drumFrontCenter = drumCenter + p.radius + p.thickness;
    const float drumBackCenter = drumCenter - p.radius - p.thickness;

    const float sideW = p.width * 0.5f + p.thickness;

    ModelBuilder mesh;

    // 连接环
    mesh.cylinderZ(0.0f, 0.0f, p.radius * 0.2 - 0.001f, p.radius * 0.3 + 0.001f, linkRadius * 0.6f, p.pinColor, 24);
    mesh.cylinderZ(0.0f, 0.0f, -p.radius * 0.2 + 0.001f, -p.radius * 0.3 - 0.001f, linkRadius * 0.6f, p.pinColor, 24);
    mesh.cylinderZ(0.0f, 0.0f, p.radius * 0.2, p.radius * 0.3, linkRadius, p.bodyColor, 24);
    mesh.cylinderZ(0.0f, 0.0f, -p.radius * 0.2, -p.radius * 0.3, linkRadius, p.bodyColor, 24);

    // 连接
    mesh.plate(osg::Vec3(linkRadius, 0.0f, p.radius * 0.2f + 0.001f),
               osg::Vec3(-linkRadius, 0.0f, p.radius * 0.2f + 0.001f),
               osg::Vec3(-linkRadius * 1.5f, linkRadius * 2.0f,p.radius * 0.2f + 0.001f),
               osg::Vec3(linkRadius * 1.5f, linkRadius * 2.0f, p.radius * 0.2f + 0.001f),
               p.radius * 0.1 - 0.002f, p.bodyColor);

    mesh.plate(osg::Vec3(-linkRadius, 0.0f, p.radius * -0.2f - 0.001f),
               osg::Vec3(linkRadius, 0.0f, p.radius * -0.2f - 0.001f),
               osg::Vec3(linkRadius * 1.5f, linkRadius * 2.0f, p.radius * -0.2f - 0.001f),
               osg::Vec3(-linkRadius * 1.5f, linkRadius * 2.0f,p.radius * -0.2f - 0.001f),
               p.radius * 0.1 - 0.002f, p.bodyColor);

    // 中间销
    mesh.cylinderX(-pinHalfW, pinHalfW, drumCenter, 0.0f, p.radius * 0.1f, p.pinColor, 24);

    // 侧边
    mesh.plate(osg::Vec3(-sideW, drumFrontCenter, p.radius * -0.3f),
               osg::Vec3(-sideW, drumFrontCenter, p.radius * 0.3f),
               osg::Vec3(-sideW, drumBackCenter, p.radius * 0.3f),
               osg::Vec3(-sideW, drumBackCenter,p.radius * -0.3f),
               p.thickness, p.bodyColor);

    mesh.plate(osg::Vec3(sideW, drumFrontCenter, p.radius * 0.3f),
               osg::Vec3(sideW, drumFrontCenter, p.radius * -0.3f),
               osg::Vec3(sideW, drumBackCenter, p.radius * -0.3f),
               osg::Vec3(sideW, drumBackCenter,p.radius * 0.3f),
               p.thickness, p.bodyColor);
    //前后边
    mesh.plate(osg::Vec3(sideW + p.thickness, drumFrontCenter, p.radius * -0.3f),
               osg::Vec3(sideW + p.thickness, drumFrontCenter, p.radius * 0.3f),
               osg::Vec3(-sideW - p.thickness, drumFrontCenter, p.radius * 0.3f),
               osg::Vec3(-sideW - p.thickness, drumFrontCenter,p.radius * -0.3f),
               p.thickness, p.bodyColor);

    mesh.plate(osg::Vec3(sideW + p.thickness, drumBackCenter, p.radius * 0.3f),
               osg::Vec3(sideW + p.thickness, drumBackCenter, p.radius * -0.3f),
               osg::Vec3(-sideW - p.thickness, drumBackCenter, p.radius * -0.3f),
               osg::Vec3(-sideW - p.thickness, drumBackCenter,p.radius * 0.3f),
               p.thickness, p.bodyColor);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
