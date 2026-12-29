#include "LoaderBucket.h"

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec2>
#include <osg/Vec3>

#include "ModelBuilder.h"
#include "GeometryUtils.h"

bool LoaderBucket::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.width <= 0.0f)        return fail("width must be > 0");
    if (p.depthBottom <= 0.0f)  return fail("depthBottom must be > 0");
    if (p.depthMainPin <= 0.0f) return fail("depthMainPin must be > 0");
    if (p.depthLinkPin <= 0.0f) return fail("depthLinkPin must be > 0");
    if (p.depthTop <= 0.0f)     return fail("depthTop must be > 0");
    if (p.thickness <= 0.0f)    return fail("thickness must be > 0");
    if (p.widthMainPin <= 0.0f) return fail("widthMainPin must be > 0");
    if (p.widthLinkPin <= 0.0f) return fail("widthLinkPin must be > 0");
    if (p.widthMainPin > p.width || p.widthLinkPin > p.width)
        return fail("widthMainPin / widthLinkPin must not be greater than width");
    if (p.angleDegMainPin <= 0.0f || p.angleDegMainPin >= 90.0f)
        return fail("angleDegMainPin must be within (0, 90) degrees");
    if (p.angleDegLinkPin <= 0.0f || p.angleDegLinkPin >= 90.0f)
        return fail("angleDegLinkPin must be within (0, 90) degrees");
    if (p.angleDegTop <= 0.0f || p.angleDegTop >= 90.0f)
        return fail("angleDegTop must be within (0, 90) degrees");
    // 各轮廓点必须落在主销前方（Y > 0），否则会越过主销所在平面
    if (p.depthBottom * std::cos(osg::inDegrees(p.angleDegMainPin)) >= p.depthMainPin)
        return fail("depthBottom too large: point K passes the main-pin plane (require depthBottom*cos(angleDegMainPin) < depthMainPin)");
    if (p.depthLinkPin * std::cos(osg::inDegrees(p.angleDegLinkPin)) >= p.depthMainPin)
        return fail("depthLinkPin too large: link ear pin passes the main-pin plane");
    if (p.depthTop * std::cos(osg::inDegrees(p.angleDegTop)) >= p.depthMainPin)
        return fail("depthTop too large: bucket lip passes the main-pin plane");
    if (p.toothCount < 0) return fail("toothCount must not be negative");
    if (p.toothCount > 0) {
        if (p.toothLength <= 0.0f || p.toothWidth <= 0.0f || p.toothHeight <= 0.0f)
            return fail("toothLength / toothWidth / toothHeight must be > 0");
        if (p.toothLength >= p.depthBottom)
            return fail("toothLength must be less than depthBottom");
        if (p.width < p.toothCount * p.toothWidth)
            return fail("width too small for toothCount teeth (require width >= toothCount * toothWidth)");
    }
    return true;
}

osg::Group* LoaderBucket::build(const LoaderBucket::Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "LoaderBucket", "invalid params: %s", why.c_str());
    }
    // ---- 角度转弧度 ----
    // 三个角度都是"铲尖->主销"方向分别与 斗口前缘方向 / 连杆耳销方向 / 底板(K点)方向 的夹角
    const float angleRadTop = osg::inDegrees(p.angleDegTop);
    const float angleRadLinkPin = osg::inDegrees(p.angleDegLinkPin);
    const float angleRadMainPin = osg::inDegrees(p.angleDegMainPin);
    // ---- 主销、连杆耳销（左右各一段，穿过耳板并向外露出 0.02m 销头）----
    const float pinR = p.depthMainPin * 0.06f;   // 销半径
    const float pinReach = p.thickness + 0.02f;  // 耳板厚 + 外露销头

    // 左右主销中心点
    osg::Vec3 mainPinLeft = osg::Vec3(p.widthMainPin / -2.0f, 0.0f, 0.0f);
    osg::Vec3 mainPinRight = osg::Vec3(p.widthMainPin / 2.0f, 0.0f, 0.0f);
    // 左右铲尖点
    osg::Vec3 toothTipLeft = osg::Vec3(p.width / -2.0f, p.depthMainPin, 0.0f);
    osg::Vec3 toothTipRight = osg::Vec3(p.width / 2.0f, p.depthMainPin, 0.0f);
    // 左右铲尖根点（从铲尖沿 -angleDegMainPin 方向退 toothLength）
    osg::Vec3 toothRootLeft = osg::Vec3(p.width / -2.0f, p.depthMainPin - p.toothLength * std::cos(angleRadMainPin),
                                        p.toothLength * std::sin(angleRadMainPin) * -1.0f);
    osg::Vec3 toothRootRight = osg::Vec3(p.width / 2.0f, p.depthMainPin - p.toothLength * std::cos(angleRadMainPin),
                                         p.toothLength * std::sin(angleRadMainPin) * -1.0f);
    // 左右副销中心点
    osg::Vec3 linkPinLeft = osg::Vec3(p.widthLinkPin / -2.0f, toothTipLeft.y() - p.depthLinkPin * std::cos(angleRadLinkPin),
                                     toothTipLeft.z() + p.depthLinkPin * std::sin(angleRadLinkPin));
    osg::Vec3 linkPinRight = osg::Vec3(p.widthLinkPin / 2.0f, toothTipRight.y() - p.depthLinkPin * std::cos(angleRadLinkPin),
                                      toothTipRight.z() + p.depthLinkPin * std::sin(angleRadLinkPin));

    // 左右斗口前缘点（顶盖上沿）：从铲尖沿 angleDegTop 方向取 depthTop
    osg::Vec3 topLeft = osg::Vec3(p.width / -2.0f, p.depthMainPin - p.depthTop * std::cos(angleRadTop),
                                  p.depthTop * std::sin(angleRadTop));
    osg::Vec3 topRight = osg::Vec3(p.width / 2.0f, p.depthMainPin - p.depthTop * std::cos(angleRadTop),
                                   p.depthTop * std::sin(angleRadTop));
    // 连杆耳销对应的后壁连接点（沿耳销方向取 95% 距离，落在背板外表面内侧）
    osg::Vec3 linkPinPLeft = osg::Vec3(p.width / -2.0f, toothTipLeft.y() - p.depthLinkPin * std::cos(angleRadLinkPin) * 0.95f,
                                      toothTipLeft.z() + p.depthLinkPin * std::sin(angleRadLinkPin) * 0.95f);
    osg::Vec3 linkPinPRight = osg::Vec3(p.width / 2.0f, toothTipRight.y() - p.depthLinkPin * std::cos(angleRadLinkPin) * 0.95f,
                                       toothTipRight.z() + p.depthLinkPin * std::sin(angleRadLinkPin) * 0.95f);
    // 主销对应的后壁连接点（沿主销方向取 95% 距离，落在背板外表面内侧）
    osg::Vec3 mainPinPLeft = osg::Vec3(p.width / -2.0f, toothTipLeft.y() - p.depthMainPin * 0.95f, toothTipLeft.z());
    osg::Vec3 mainPinPRight = osg::Vec3(p.width / 2.0f, toothTipRight.y() - p.depthMainPin * 0.95f, toothTipRight.z());

    mainPinPLeft = GeometryUtils::extendLine(linkPinPLeft, mainPinPLeft,pinR);
    mainPinPRight = GeometryUtils::extendLine(linkPinPRight, mainPinPRight, pinR);

    linkPinPLeft = GeometryUtils::extendLine(mainPinPLeft,linkPinPLeft, pinR * 2);
    linkPinPRight = GeometryUtils::extendLine(mainPinPRight,linkPinPRight, pinR * 2);

    // 底板左右K点坐标
    osg::Vec3 kLeft = osg::Vec3(p.width / -2.0f, p.depthMainPin - p.depthBottom * std::cos(angleRadMainPin),
                                p.depthBottom * std::sin(angleRadMainPin) * -1.0f);
    osg::Vec3 kRight = osg::Vec3(p.width / 2.0f, p.depthMainPin - p.depthBottom * std::cos(angleRadMainPin),
                                 p.depthBottom * std::sin(angleRadMainPin) * -1.0f);

    ModelBuilder mesh;

    // 主销（与动臂前端铰接，铲斗绕其转动）
    mesh.cylinderX(mainPinLeft.x() + p.thickness, mainPinLeft.x() - pinReach,
                   mainPinLeft.y(), mainPinLeft.z(), pinR, p.pinColor, 24);
    mesh.cylinderX(mainPinRight.x() - p.thickness, mainPinRight.x() + pinReach,
                   mainPinRight.y(), mainPinRight.z(), pinR, p.pinColor, 24);
    // 连杆耳销（与拉杆铰接）
    mesh.cylinderX(linkPinLeft.x() + p.thickness, linkPinLeft.x() - pinReach,
                   linkPinLeft.y(), linkPinLeft.z(), pinR, p.pinColor, 24);
    mesh.cylinderX(linkPinRight.x() - p.thickness, linkPinRight.x() + pinReach,
                   linkPinRight.y(), linkPinRight.z(), pinR, p.pinColor, 24);

    // ---- 斗背左右耳板：贴在背板外侧，同时包住主销与连杆耳销 ----
//    mesh.plateCentered(mainPinLeft, linkPinLeft,
//                       osg::Vec3(, mainPinPLeft.y(), mainPinPLeft.z()),
//                       osg::Vec3(),
//                       p.thickness * 0.8f, p.pinColor);
//    mesh.plateCentered();

    // ---- 上平面（顶盖）：从斗口前缘 lip 到后壁顶，封闭斗顶，只有前方开口 ----
    mesh.plate(linkPinPLeft, linkPinPRight, topRight, topLeft, p.thickness, p.bodyColor);
    // ---- 后壁：跨宽度，内外两层 ----
    mesh.plate(mainPinPLeft, mainPinPRight, linkPinPRight, linkPinPLeft, p.thickness, p.bodyColor);
    mesh.plate(kLeft, kRight, mainPinPRight, mainPinPLeft, p.thickness, p.bodyColor);
    // ---- 底板：平面板，从切削刃 (Y=0, Z=0) 沿倾角 beta 直达后壁底 ----
    mesh.plate(toothRootLeft, toothRootRight, kRight, kLeft, p.thickness, p.bodyColor);

    // ---- 左右侧板：由底板边到上缘的条带，每侧内外两层 ----
    // ---- 左侧板 ----
    std::vector<osg::Vec3> pointsLeft;
    pointsLeft.push_back(osg::Vec3(toothRootLeft.x() + 0.01f, toothRootLeft.y(), toothRootLeft.z()));
    pointsLeft.push_back(osg::Vec3(kLeft.x() + 0.01f, kLeft.y(), kLeft.z()));
    pointsLeft.push_back(osg::Vec3(mainPinPLeft.x() + 0.01f, mainPinPLeft.y(), mainPinPLeft.z()));
    pointsLeft.push_back(osg::Vec3(linkPinPLeft.x() + 0.01f, linkPinPLeft.y(), linkPinPLeft.z()));
    pointsLeft.push_back(osg::Vec3(topLeft.x() + 0.01f, topLeft.y(), topLeft.z()));
    mesh.plate(pointsLeft, p.thickness, p.bodyColor);
    // ---- 右侧板 ----
    std::vector<osg::Vec3> pointsRight;
    pointsRight.push_back(osg::Vec3(toothRootRight.x() - 0.01f, toothRootRight.y(), toothRootRight.z()));
    pointsRight.push_back(osg::Vec3(topRight.x() - 0.01f, topRight.y(), topRight.z()));
    pointsRight.push_back(osg::Vec3(linkPinPRight.x() - 0.01f, linkPinPRight.y(), linkPinPRight.z()));
    pointsRight.push_back(osg::Vec3(mainPinPRight.x() - 0.01f, mainPinPRight.y(), mainPinPRight.z()));
    pointsRight.push_back(osg::Vec3(kRight.x() - 0.01f, kRight.y(), kRight.z()));
    mesh.plate(pointsRight, p.thickness, p.bodyColor);

    // ---- 斗齿：长方体齿根 + 沿全长等宽、收拢为一条横线的齿尖（楔形棱柱）----
    if (p.toothCount > 0) {
        // 点绕序决定的法线，以及挤出方向（法线反方向）
        std::vector<osg::Vec3> pointsBottom;
        pointsBottom.push_back(toothRootLeft);
        pointsBottom.push_back(toothRootRight);
        pointsBottom.push_back(kRight);
        pointsBottom.push_back(kLeft);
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
