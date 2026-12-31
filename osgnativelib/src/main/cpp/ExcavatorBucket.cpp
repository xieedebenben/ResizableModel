#include "ExcavatorBucket.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec2>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool ExcavatorBucket::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
//    if (p.width <= 0.0f || p.depth <= 0.0f || p.height <= 0.0f)
//        return fail("width / depth / height must be > 0");
//    if (p.plateThickness <= 0.0f) return fail("plateThickness must be > 0");
//    if (p.mountWidth <= 0.0f || p.mountWidth > p.width)
//        return fail("mountWidth must be within (0, width]");
//    if (p.pinRadius <= 0.0f) return fail("pinRadius must be > 0");
//    if (p.toothCount < 0) return fail("toothCount must not be negative");
//    if (p.toothCount > 0) {
//        if (p.toothLength <= 0.0f || p.toothWidth <= 0.0f)
//            return fail("toothLength / toothWidth must be > 0");
//        if (p.width < p.toothCount * p.toothWidth)
//            return fail("width too small for toothCount teeth");
//    }
    return true;
}

osg::Group* ExcavatorBucket::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "ExcavatorBucket",
                            "invalid params: %s", why.c_str());
    }
    float angleRadPin = osg::inDegrees(p.angleDegPin);
    float angleRadK = osg::inDegrees(p.angleDegK);

    osg::Vec3 mainPinPoint = osg::Vec3(0.0f, 0.0f, 0.0f);
    osg::Vec3 linkPinPoint = osg::Vec3(0.0f,
                                         p.mountLength * std::cos(angleRadPin),
                                         p.mountLength * std::sin(angleRadPin));

    float pinDis = p.width * 0.2f;
    float pinRadius = p.mountLength * 0.2f;

    // 连杆耳销对应的后壁连接点（沿耳销方向取 95% 距离，落在背板外表面内侧）
    osg::Vec3 linkPinPLeft = osg::Vec3(p.width / -2.0f, linkPinPoint.y() + pinRadius * 2.0f,
                                       linkPinPoint.z() + pinRadius * 3.0f);
    osg::Vec3 linkPinPRight = osg::Vec3(p.width / 2.0f, linkPinPoint.y() + pinRadius * 2.0f,
                                        linkPinPoint.z() + pinRadius * 3.0f);
    // 主销对应的后壁连接点（沿主销方向取 95% 距离，落在背板外表面内侧）
    osg::Vec3 mainPinPLeft = osg::Vec3(p.width / -2.0f, mainPinPoint.y() + pinRadius * 0.5f,
                                       mainPinPoint.z() + pinRadius);
    osg::Vec3 mainPinPRight = osg::Vec3(p.width / 2.0f, mainPinPoint.y() + pinRadius * 0.5f,
                                        mainPinPoint.z() + pinRadius);

    // 左右铲尖点
    osg::Vec3 toothTipLeft = osg::Vec3(p.width / -2.0f, p.length, 0.0f);
    osg::Vec3 toothTipRight = osg::Vec3(p.width / 2.0f, p.length, 0.0f);

    // 左右铲尖根点（从铲尖沿 -angleDegMainPin 方向退 toothLength）
    osg::Vec3 toothRootLeft = osg::Vec3(p.width / -2.0f, p.length - p.toothLength * std::cos(angleRadK),
                                        p.toothLength * std::sin(angleRadK));
    osg::Vec3 toothRootRight = osg::Vec3(p.width / 2.0f, p.length - p.toothLength * std::cos(angleRadK),
                                         p.toothLength * std::sin(angleRadK));

    // 底板左右K点坐标
    osg::Vec3 kLeft = osg::Vec3(p.width / -2.0f, p.length - p.kdepth * std::cos(angleRadK),
                                p.kdepth * std::sin(angleRadK));
    osg::Vec3 kRight = osg::Vec3(p.width / 2.0f, p.length - p.kdepth * std::cos(angleRadK),
                                 p.kdepth * std::sin(angleRadK));

    float k2k1depth = (p.length / std::cos(angleRadK) - p.kdepth) * 0.5f;
    // 底板左右K点坐标
    osg::Vec3 k2Left = osg::Vec3(p.width / -2.0f, kLeft.y() - k2k1depth * std::cos(angleRadK),
                                 kLeft.z() + k2k1depth * std::sin(angleRadK) * 0.5f);
    osg::Vec3 k2Right = osg::Vec3(p.width / 2.0f, kRight.y() - k2k1depth * std::cos(angleRadK),
                                  kRight.z() + k2k1depth * std::sin(angleRadK) * 0.5f);

    ModelBuilder mesh;

    // 主销（与动臂前端铰接，铲斗绕其转动）
    // 左
    mesh.cylinderX(mainPinPoint.x() - pinDis + 0.001f, mainPinPoint.x() - pinDis + p.thickness * 2.0f - 0.001f,
                   mainPinPoint.y(), mainPinPoint.z(), pinRadius, p.bodyColor, 24);
    mesh.cylinderX(mainPinPoint.x() - pinDis, mainPinPoint.x() - pinDis + p.thickness * 2.0f,
                   mainPinPoint.y(), mainPinPoint.z(), pinRadius * 0.6f, p.pinColor, 24);
    // 右
    mesh.cylinderX(mainPinPoint.x() + pinDis - 0.001f, mainPinPoint.x() + pinDis - p.thickness * 2.0f + 0.001f,
                   mainPinPoint.y(), mainPinPoint.z(), pinRadius, p.bodyColor, 24);
    mesh.cylinderX(mainPinPoint.x() + pinDis, mainPinPoint.x() + pinDis - p.thickness * 2.0f,
                   mainPinPoint.y(), mainPinPoint.z(), pinRadius * 0.6f, p.pinColor, 24);
    // 副销
    // 左
    mesh.cylinderX(linkPinPoint.x() - pinDis + 0.001f, linkPinPoint.x() - pinDis + p.thickness * 2.0f - 0.001f,
                   linkPinPoint.y(), linkPinPoint.z(), pinRadius, p.bodyColor, 24);
    mesh.cylinderX(linkPinPoint.x() - pinDis, linkPinPoint.x() - pinDis + p.thickness * 2.0f,
                   linkPinPoint.y(), linkPinPoint.z(), pinRadius * 0.6f, p.pinColor, 24);
    // 右
    mesh.cylinderX(linkPinPoint.x() + pinDis - 0.001f, linkPinPoint.x() + pinDis - p.thickness * 2.0f + 0.001f,
                   linkPinPoint.y(), linkPinPoint.z(), pinRadius, p.bodyColor, 24);
    mesh.cylinderX(linkPinPoint.x() + pinDis, linkPinPoint.x() + pinDis - p.thickness * 2.0f,
                   linkPinPoint.y(), linkPinPoint.z(), pinRadius * 0.6f, p.pinColor, 24);

    // ---- 左侧连接板 ----
    std::vector<osg::Vec3> leftPinPoints;
    leftPinPoints.emplace_back(mainPinPoint.x() - pinDis + p.thickness * 0.5f, mainPinPoint.y(), mainPinPoint.z());
    leftPinPoints.emplace_back(linkPinPoint.x() - pinDis + p.thickness * 0.5f, linkPinPoint.y(), linkPinPoint.z());
    leftPinPoints.emplace_back(linkPinPoint.x() - pinDis + p.thickness * 0.5f, linkPinPLeft.y(), linkPinPLeft.z());
    leftPinPoints.emplace_back(mainPinPoint.x() - pinDis + p.thickness * 0.5f, mainPinPLeft.y(), mainPinPLeft.z());
    mesh.plate(leftPinPoints, p.thickness, p.bodyColor);
    // ---- 右侧连接板 ----
    std::vector<osg::Vec3> rightPinPoints;
    rightPinPoints.emplace_back(linkPinPoint.x() + pinDis - p.thickness * 0.5f, linkPinPoint.y(), linkPinPoint.z());
    rightPinPoints.emplace_back(mainPinPoint.x() + pinDis - p.thickness * 0.5f, mainPinPoint.y(), mainPinPoint.z());
    rightPinPoints.emplace_back(mainPinPoint.x() + pinDis - p.thickness * 0.5f, mainPinPRight.y(), mainPinPRight.z());
    rightPinPoints.emplace_back(linkPinPoint.x() + pinDis - p.thickness * 0.5f, linkPinPRight.y(), linkPinPRight.z());
    mesh.plate(rightPinPoints, p.thickness, p.bodyColor);

    // ---- 上平面（顶盖）：从斗口前缘 lip 到后壁顶，封闭斗顶，只有前方开口 ----
    mesh.plate(mainPinPLeft,mainPinPRight, linkPinPRight, linkPinPLeft, p.thickness, p.bodyColor);
    // ---- 后壁：跨宽度，内外两层 ----
    mesh.plate(linkPinPLeft, linkPinPRight, k2Right, k2Left, p.thickness, p.bodyColor);
    mesh.plate(k2Left, k2Right, kRight, kLeft, p.thickness, p.bodyColor);
    // ---- 底板：平面板，从切削刃 (Y=0, Z=0) 沿倾角 beta 直达后壁底 ----
    mesh.plate(kLeft, kRight, toothRootRight, toothRootLeft, p.thickness, p.bodyColor);

    // ---- 左右侧板：由底板边到上缘的条带，每侧内外两层 ----
    // ---- 左侧板 ----
    std::vector<osg::Vec3> pointsLeft;
    pointsLeft.emplace_back(k2Left.x() + 0.01f, k2Left.y(), k2Left.z());
    pointsLeft.emplace_back(kLeft.x() + 0.01f, kLeft.y(), kLeft.z());
    pointsLeft.emplace_back(toothRootLeft.x() + 0.01f, toothRootLeft.y(), toothRootLeft.z());
    pointsLeft.emplace_back(mainPinPLeft.x() + 0.01f, mainPinPLeft.y(), mainPinPLeft.z());
    pointsLeft.emplace_back(linkPinPLeft.x() + 0.01f, linkPinPLeft.y(), linkPinPLeft.z());
    mesh.plate(pointsLeft, p.thickness, p.bodyColor);
    // ---- 右侧板 ----
    std::vector<osg::Vec3> pointsRight;
    pointsRight.emplace_back(mainPinPRight.x() - 0.01f, mainPinPRight.y(), mainPinPRight.z());
    pointsRight.emplace_back(toothRootRight.x() - 0.01f, toothRootRight.y(), toothRootRight.z());
    pointsRight.emplace_back(kRight.x() - 0.01f, kRight.y(), kRight.z());
    pointsRight.emplace_back(k2Right.x() - 0.01f, k2Right.y(), k2Right.z());
    pointsRight.emplace_back(linkPinPRight.x() - 0.01f, linkPinPRight.y(), linkPinPRight.z());
    mesh.plate(pointsRight, p.thickness, p.bodyColor);

    // ---- 斗齿：长方体齿根 + 沿全长等宽、收拢为一条横线的齿尖（楔形棱柱）----
    if (p.toothCount > 0) {
        // 点绕序决定的法线，以及挤出方向（法线反方向）
        std::vector<osg::Vec3> pointsBottom;
        pointsBottom.push_back(toothRootRight);
        pointsBottom.push_back(toothRootLeft);
        pointsBottom.push_back(kLeft);
        pointsBottom.push_back(kRight);
        const osg::Vec3 normal = ModelBuilder::planeNormal(pointsBottom);
        const osg::Vec3 offset = normal * (-1.0f * p.toothHeight);
        osg::Vec3 toothRootUpLeft = toothRootLeft + offset;
        osg::Vec3 toothRootUpRight = toothRootRight + offset;

        const float halfW = p.width * 0.5f;
        // 相邻两齿在 X 方向的间距：首尾齿外缘与斗宽齐平
        const float toothInterval = (p.toothCount <= 1)
                                    ? 0.0f
                                    : (p.width - p.toothWidth) / (p.toothCount - 1);
        for (int i = 0; i < p.toothCount; ++i) {
            // 本齿在 X 方向的左右边界
            const float x0 = (p.toothCount == 1)
                             ? -p.toothWidth * 0.5f
                             : -halfW + i * toothInterval;
            const float x1 = x0 + p.toothWidth;
            // 相对左侧基准点 / 右侧基准点的 X 偏移
            const osg::Vec3 dxL(x0 - toothTipLeft.x(), 0.0f, 0.0f);
            const osg::Vec3 dxR(x1 - toothTipRight.x(), 0.0f, 0.0f);

            const osg::Vec3 tipL = toothTipLeft + dxL;
            const osg::Vec3 tipR = toothTipRight + dxR;
            const osg::Vec3 rootL = toothRootLeft + dxL;
            const osg::Vec3 rootR = toothRootRight + dxR;
            const osg::Vec3 rootUpL = toothRootUpLeft + dxL;
            const osg::Vec3 rootUpR = toothRootUpRight + dxR;

            mesh.quad(tipL, tipR, rootR, rootL, p.edgeColor);          // 底面
            mesh.quad(rootL, rootR, rootUpR, rootUpL, p.edgeColor);    // 齿根端面
            mesh.quad(rootUpL, rootUpR, tipR, tipL, p.edgeColor);      // 顶面
            mesh.tri(tipL, rootL, rootUpL, p.edgeColor);               // 左侧三角形
            mesh.tri(tipR, rootUpR, rootR, p.edgeColor);               // 右侧三角形
        }
    }

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
