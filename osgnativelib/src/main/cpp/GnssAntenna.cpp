//
// Created by 10414 on 2026/12/24.
//

#include "GnssAntenna.h"

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool GnssAntenna::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.radius <= 0.0f)     return fail("radius must be > 0");
    if (p.height <= 0.0f)     return fail("height must be > 0");
    if (p.poleRadius <= 0.0f) return fail("poleRadius must be > 0");
    if (p.poleRadius >= p.radius) return fail("poleRadius must be less than radius");
    if (p.poleHeight < 0.0f)  return fail("poleHeight must not be negative");
    if (p.baseHeight < 0.0f)  return fail("baseHeight must not be negative");
    if (p.baseHeight > 0.0f && p.baseRadius <= 0.0f)
        return fail("baseRadius must be > 0 when baseHeight > 0");
    return true;
}

osg::Group *GnssAntenna::build(const GnssAntenna::Params &p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "GnssAntenna", "invalid params: %s", why.c_str());
    }
    osg::Group* root = new osg::Group;
    if (p.radius <= 0.0f || p.height <= 0.0f) {
        return root;   // 非法尺寸：返回空节点，避免生成退化几何
    }

    // 沿 +Y 由下而上：底面 -> 底座顶 -> 立杆顶 -> 天线底/胶条/顶盖
    const osg::Vec3 baseBottom(0.0f, 0.0f, 0.0f);
    const float baseTopY = std::max(0.0f, p.baseHeight);
    const osg::Vec3 baseTop(0.0f, baseTopY, 0.0f);
    const osg::Vec3 poleTop(0.0f, baseTopY + p.poleHeight, 0.0f);
    // 天线罩按高度的 30% / 60% / 70% / 100% 分段
    const osg::Vec3 antFoot(0.0f, poleTop.y() + p.height * 0.30f, 0.0f);
    const osg::Vec3 antBody(0.0f, poleTop.y() + p.height * 0.60f, 0.0f);
    const osg::Vec3 antTape(0.0f, poleTop.y() + p.height * 0.70f, 0.0f);
    const osg::Vec3 antHead(0.0f, poleTop.y() + p.height, 0.0f);

    ModelBuilder mesh;
    // 底座（有足够高度时才绘制）
    if (p.baseHeight > 0.0f && p.baseRadius > 0.0f) {
        mesh.cylinder(baseBottom, baseTop, p.baseRadius, p.baseColor, 24);
    }
    // 立杆
    if (p.poleHeight > 0.0f && p.poleRadius > 0.0f) {
        mesh.cylinder(baseTop, poleTop, p.poleRadius, p.poleColor, 24);
    }
    // 立杆顶部连接座（螺孔位）
    mesh.cylinder(poleTop, antFoot, p.poleRadius + 0.01f, p.bodyColor, 24);
    // 天线底盖：半径比外罩略小 5mm
    const float bottomRadius = std::max(p.radius - 0.005f, p.poleRadius + 0.005f);
    mesh.cylinder(antFoot, antBody, bottomRadius, p.bodyColor, 24);
    // 胶条（黑色环带）
    mesh.cylinder(antBody, antTape, p.radius, p.baseColor, 24);
    // 天线顶盖（圆台，从 radius 收到 poleRadius）
    mesh.cone(antTape, antHead, p.radius, p.poleRadius, p.topColor, 24);

    root->addChild(mesh.node());
    return root;
}
