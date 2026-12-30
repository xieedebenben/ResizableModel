#include "RollerDrum.h"

#include <android/log.h>

#include <cmath>
#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec2>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool RollerDrum::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.drumRadius <= 0.0f || p.drumWidth <= 0.0f)
        return fail("drumRadius / drumWidth must be > 0");
    if (p.drumSides < 8) return fail("drumSides must not be less than 8");
    if (p.forkGap < 0.0f) return fail("forkGap must not be negative");
    if (p.forkPlateThickness <= 0.0f || p.forkPlateHalfWidth <= 0.0f)
        return fail("forkPlateThickness / forkPlateHalfWidth must be > 0");
    if (p.forkPivotY <= 0.0f || p.forkPivotZ <= 0.0f)
        return fail("forkPivotY / forkPivotZ must be > 0");
    if (p.pivotPinRadius <= 0.0f || p.axleRadius <= 0.0f || p.hubRadius <= 0.0f)
        return fail("pivotPinRadius / axleRadius / hubRadius must be > 0");
    if (p.hubRadius >= p.drumRadius)
        return fail("hubRadius must be less than drumRadius");
    if (p.scraperThickness <= 0.0f) return fail("scraperThickness must be > 0");
    return true;
}

osg::Group* RollerDrum::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "RollerDrum", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float halfW = p.drumWidth * 0.5f;
    // 叉架侧板的内/外表面与中心位置（局部 X 坐标）
    const float forkInner = halfW + p.forkGap;
    const float forkOuter = forkInner + p.forkPlateThickness;
    const float forkCenter = (forkInner + forkOuter) * 0.5f;

    // ---- 钢轮主体（轴线沿 X，中心在原点）----
    mesh.cylinderX(-halfW, halfW, 0.0f, 0.0f, p.drumRadius, p.drumColor, p.drumSides);

    // ---- 两端轴承座（略凸出钢轮端面的圆盘）----
    const float hubOut = forkInner - 0.005f;
    for (int sx = -1; sx <= 1; sx += 2) {
        const float xEnd = sx * halfW;
        const float xHub = sx * hubOut;
        mesh.cylinderX(xEnd, xHub, 0.0f, 0.0f, p.drumRadius * 0.55f,
                       p.darkColor, 20);
    }

    // ---- 中心轴（贯穿两侧叉架并外露销头）----
    const float axleOut = forkOuter + 0.04f;
    mesh.cylinderX(-axleOut, axleOut, 0.0f, 0.0f, p.axleRadius, p.pinColor, 14);

    // ---- 左右叉架侧板：从钢轮轴心斜伸到铰接销 ----
    // 在 YZ 平面内沿"轴心 -> 铰点"方向构造矩形臂，再沿 X 挤出成板。
    const float dLen = std::sqrt(p.forkPivotY * p.forkPivotY +
                                 p.forkPivotZ * p.forkPivotZ);
    const float uy = p.forkPivotY / dLen;
    const float uz = p.forkPivotZ / dLen;
    // 垂直方向（在 YZ 平面内垂直于臂）
    const float py = -uz;
    const float pz = uy;
    const float hw = p.forkPlateHalfWidth;
    std::vector<osg::Vec2> armPoly;
    armPoly.push_back(osg::Vec2( py * hw,                pz * hw));
    armPoly.push_back(osg::Vec2(-py * hw,               -pz * hw));
    armPoly.push_back(osg::Vec2(p.forkPivotY - py * hw,  p.forkPivotZ - pz * hw));
    armPoly.push_back(osg::Vec2(p.forkPivotY + py * hw,  p.forkPivotZ + pz * hw));
    for (int sx = -1; sx <= 1; sx += 2) {
        const float x0 = sx * forkInner;
        const float x1 = sx * forkOuter;
        mesh.plateX(armPoly, x0, x1, p.bodyColor);
        // 轴心与铰点处的加强圆盘
        mesh.cylinderX(sx * forkInner, sx * (forkOuter + 0.02f),
                       0.0f, 0.0f, p.hubRadius, p.darkColor, 18);
        mesh.cylinderX(sx * forkInner, sx * (forkOuter + 0.02f),
                       p.forkPivotY, p.forkPivotZ, p.hubRadius * 0.95f,
                       p.darkColor, 18);
    }

    // ---- 铰接销（连接 RollerBody 前叉架铰座）----
    mesh.cylinderX(-(forkOuter + 0.05f), forkOuter + 0.05f,
                   p.forkPivotY, p.forkPivotZ, p.pivotPinRadius, p.pinColor, 14);

    // ---- 刮泥板：贴在钢轮前下方，随钢轮弧面布置 ----
    const float scraperY = -p.drumRadius * 0.42f;
    const float scraperZ = -std::sqrt(p.drumRadius * p.drumRadius -
                                      scraperY * scraperY) -
                           p.scraperThickness * 0.5f - 0.02f;
    mesh.box(0.0f, scraperY, scraperZ,
             p.drumWidth * 0.92f, 0.10f, p.scraperThickness, p.darkColor);
    // 刮泥板两端沿钢轮端面与叉架侧板之间缝隙向后伸出的安装耳
    const float earX = halfW + p.forkGap * 0.5f;
    const float earThick = p.forkGap > 0.02f ? p.forkGap * 0.9f : 0.02f;
    const float earBackZ = -p.drumRadius * 0.20f;
    for (int sx = -1; sx <= 1; sx += 2) {
        mesh.box(sx * earX, scraperY, (scraperZ + earBackZ) * 0.5f,
                 earThick, 0.06f, earBackZ - scraperZ, p.darkColor);
    }

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
