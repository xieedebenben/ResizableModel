#include "LoaderBody.h"

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <osg/Math>
#include <osg/Vec3>

#include "ModelBuilder.h"

namespace {

// ---- 车轮/驾驶室等的局部造型比例常量 ----
const float kTreadRaise      = 1.006f;  // 胎纹外凸：胎纹半径 = 轮胎半径 * 该系数
const float kTreadSpan       = 0.92f;   // 胎纹沿轮胎宽度覆盖比例
const float kRimInset        = 0.55f;   // 轮毂内侧端面位置（相对胎宽一半）
const float kHubAxleRatio    = 0.30f;   // 轮毂中心深色轴头半径相对轮毂半径
const float kLampOffsetY     = 0.57f;   // 塔座工作灯相对塔座底部的高度
const float kCabFloorThick   = 0.14f;   // 驾驶室地板厚度
const float kCabRoofThick    = 0.16f;   // 驾驶室顶棚厚度
const float kCabRoofMargin   = 0.17f;   // 顶棚相对驾驶室每侧外伸量
const float kGlassInsetX     = 0.045f;  // 玻璃相对立柱内缩（X）
const float kGlassInsetYBot  = 0.18f;   // 玻璃底部相对地板抬高
const float kGlassInsetYTop  = 0.14f;   // 玻璃顶部相对顶棚降低
const float kGlassInsetZ     = 0.05f;   // 玻璃前后相对驾驶室边缘内缩
const float kRoofLampX       = 0.55f;   // 车顶工作灯中心 |X|
const float kRoofLampZBack   = 0.10f;   // 车顶灯相对驾驶室前缘后移量
const float kSeatZRatio      = 0.16f;   // 座椅中心相对驾驶室中心的 Z 偏移比例
const float kSeatCushionY    = 0.42f;   // 座垫相对地板高度
const float kSeatBackY       = 0.82f;   // 靠背相对地板高度
const float kSteerZRatio     = 0.24f;   // 方向盘相对驾驶室前缘的 Z 位置比例
const float kGrilleCount     = 5.0f;    // 机罩侧面散热格栅条数
const float kGrilleStart     = 0.25f;   // 第一条格栅相对机罩长度的位置比例
const float kGrilleStep      = 0.14f;   // 格栅间距相对机罩长度的比例
const float kCwFrontOverlap  = 0.05f;   // 配重前缘压入机罩后缘的重叠量
const float kCwUpperTopInset = 0.09f;   // 配重下半部高出车架顶面的量
const float kCwUpperLenRatio = 0.86f;   // 配重上半部长度比例
const float kCwUpperZRatio   = 0.55f;   // 配重上半部中心相对配重长度的比例
const float kTowerFootW      = 0.06f;   // 塔座底部加强脚每侧加宽
const float kTowerFootH      = 0.20f;   // 塔座底部加强脚高度
const float kTiltBracketW    = 0.30f;   // 转斗油缸锚点座宽
const float kTiltBracketH    = 0.50f;   // 转斗油缸锚点座高
const float kTiltBracketD    = 0.20f;   // 转斗油缸锚点座深

/** 一个车轮：轮胎 + 胎纹 + 两侧轮毂 + 轮毂中心。 */
void addWheel(ModelBuilder& mesh, float x, float z, const LoaderBody::Params& p) {
    const float y = p.wheelRadius;
    const float halfW = p.wheelWidth * 0.5f;
    const osg::Vec4 tread(0.17f, 0.18f, 0.20f, 1.0f);

    // 轮胎主体（沿 X 轴）
    mesh.cylinder(osg::Vec3(x - halfW, y, z), osg::Vec3(x + halfW, y, z),
                  p.wheelRadius, p.darkColor, p.wheelSides);

    // 胎面凸纹：沿圆周分段的小面片
    const int seg = std::max(8, p.wheelSides);
    const float rr = p.wheelRadius * kTreadRaise;
    for (int i = 0; i < seg; ++i) {
        const float t0 = 2.0f * osg::PIf * (i + 0.12f) / seg;
        const float t1 = 2.0f * osg::PIf * (i + 0.88f) / seg;
        const float tx = halfW * kTreadSpan;
        const osg::Vec3 a(x - tx, y + rr * std::cos(t0), z + rr * std::sin(t0));
        const osg::Vec3 b(x - tx, y + rr * std::cos(t1), z + rr * std::sin(t1));
        const osg::Vec3 c(x + tx, y + rr * std::cos(t1), z + rr * std::sin(t1));
        const osg::Vec3 d(x + tx, y + rr * std::cos(t0), z + rr * std::sin(t0));
        mesh.quad(a, b, c, d, tread);
    }

    // 两侧轮毂（略突出胎侧）
    const float rimOut = halfW + 0.02f;
    mesh.cylinder(osg::Vec3(x - rimOut, y, z), osg::Vec3(x - halfW * kRimInset, y, z),
                  p.rimRadius, p.rimColor, p.wheelSides);
    mesh.cylinder(osg::Vec3(x + halfW * kRimInset, y, z), osg::Vec3(x + rimOut, y, z),
                  p.rimRadius, p.rimColor, p.wheelSides);
    // 轮毂内凹的深色轴头
    mesh.cylinder(osg::Vec3(x - rimOut - 0.02f, y, z),
                  osg::Vec3(x + rimOut + 0.02f, y, z),
                  p.rimRadius * kHubAxleRatio, p.darkColor, 10);
}

/** 轮上挡泥板：沿轮胎上方圆弧扫掠的板条。 */
void addFender(ModelBuilder& mesh, float x, float zCenter, float yCenter,
               float radius, float widthAlongX, float thickness,
               const osg::Vec4& color) {
    std::vector<osg::Vec3> path;
    const int seg = 12;
    for (int i = 0; i <= seg; ++i) {
        const float ang = osg::inDegrees(18.0f + 144.0f * i / seg);
        path.push_back(osg::Vec3(x,
                                 yCenter + radius * std::sin(ang),
                                 zCenter + radius * std::cos(ang)));
    }
    mesh.beam(path, widthAlongX, widthAlongX, thickness, thickness, color);
}

}  // namespace

bool LoaderBody::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    // ---- 车架 ----
    if (p.frameFrontZ >= p.frameRearZ) return fail("frameFrontZ must be less than frameRearZ");
    if (p.hingeZ <= p.frameFrontZ || p.hingeZ >= p.frameRearZ)
        return fail("hingeZ must be within (frameFrontZ, frameRearZ)");
    if (p.frameWidth <= 0.0f) return fail("frameWidth must be > 0");
    if (p.frameFloorY < 0.0f) return fail("frameFloorY must not be negative");
    if (p.frameTopY <= p.frameFloorY) return fail("frameTopY must be greater than frameFloorY");
    if (p.frontFrameTopY <= p.frameFloorY || p.frontFrameTopY > p.frameTopY)
        return fail("frontFrameTopY must be within (frameFloorY, frameTopY]");
    // ---- 车轮 ----
    if (p.wheelRadius <= 0.0f || p.wheelWidth <= 0.0f)
        return fail("wheelRadius / wheelWidth must be > 0");
    if (p.rimRadius <= 0.0f || p.rimRadius >= p.wheelRadius)
        return fail("rimRadius must be within (0, wheelRadius)");
    if (p.wheelSides < 6) return fail("wheelSides must not be less than 6");
    if (p.wheelTrack <= p.frameWidth)
        return fail("wheelTrack must be greater than frameWidth (wheels outside the frame)");
    if (p.frontWheelZ >= p.rearWheelZ)
        return fail("frontWheelZ must be less than rearWheelZ");
    if (p.frontWheelZ <= p.frameFrontZ || p.rearWheelZ >= p.frameRearZ)
        return fail("front/rear wheel centers must be between frameFrontZ and frameRearZ");
    if (p.fenderGap < 0.0f || p.fenderThickness <= 0.0f || p.fenderExtraWidth < 0.0f)
        return fail("fenderGap / fenderExtraWidth must not be negative, fenderThickness must be > 0");
    // ---- 驾驶室 ----
    if (p.cabFrontZ >= p.cabRearZ) return fail("cabFrontZ must be less than cabRearZ");
    if (p.cabWidth <= 0.0f) return fail("cabWidth must be > 0");
    if (p.cabRoofY <= p.cabFloorY) return fail("cabRoofY must be greater than cabFloorY");
    if (p.cabFloorY < p.frameTopY) return fail("cabFloorY must not be below frameTopY");
    if (p.cabPillarWidth <= 0.0f || p.cabPillarWidth >= p.cabWidth * 0.5f)
        return fail("cabPillarWidth must be within (0, cabWidth/2)");
    // ---- 机罩 / 配重 ----
    if (p.hoodFrontZ >= p.hoodRearZ) return fail("hoodFrontZ must be less than hoodRearZ");
    if (p.hoodTopY <= p.frameTopY) return fail("hoodTopY must be greater than frameTopY");
    if (p.counterweightZ <= p.hoodRearZ) return fail("counterweightZ must be greater than hoodRearZ");
    if (p.counterweightTopY <= p.frameTopY) return fail("counterweightTopY must be greater than frameTopY");
    // ---- 动臂塔座 / 油缸锚点 ----
    if (p.towerFrontZ < p.frameFrontZ || p.towerFrontZ >= p.cabFrontZ)
        return fail("towerFrontZ must be within [frameFrontZ, cabFrontZ)");
    if (p.towerWidth <= 0.0f) return fail("towerWidth must be > 0");
    if (p.towerSpacing <= p.towerWidth)
        return fail("towerSpacing must be greater than towerWidth (towers must not overlap)");
    if (p.towerTopY <= p.frontFrameTopY) return fail("towerTopY must be greater than frontFrameTopY");
    if (p.boomPinY < p.frontFrameTopY || p.boomPinY > p.towerTopY)
        return fail("boomPinY must be within [frontFrameTopY, towerTopY]");
    if (p.boomPinZ < p.towerFrontZ || p.boomPinZ > p.cabFrontZ)
        return fail("boomPinZ must be within [towerFrontZ, cabFrontZ]");
    if (p.boomBossR <= 0.0f) return fail("boomBossR must be > 0");
    if (p.pinRadius <= 0.0f) return fail("pinRadius must be > 0");
    if (p.tiltAnchorY <= p.frameTopY) return fail("tiltAnchorY must be greater than frameTopY");
    if (p.tiltAnchorZ < p.towerFrontZ) return fail("tiltAnchorZ must not be less than towerFrontZ");
    if (p.liftAnchorX <= 0.0f || p.liftAnchorX >= p.frameWidth * 0.5f)
        return fail("liftAnchorX must be within (0, frameWidth/2)");
    if (p.liftAnchorY <= p.frameFloorY) return fail("liftAnchorY must be greater than frameFloorY");
    if (p.liftAnchorZ < p.frameFrontZ || p.liftAnchorZ > p.frameRearZ)
        return fail("liftAnchorZ must be within [frameFrontZ, frameRearZ]");
    return true;
}

osg::Group* LoaderBody::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "LoaderBody", "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    // ---- 车架：前段低车架(给举升油缸让位) + 驾驶室下方车架 + 后车架 ----
    const float frameCY = (p.frameFloorY + p.frameTopY) * 0.5f;
    const float frameH  = p.frameTopY - p.frameFloorY;

    // 塔座前方的低车架（从 frameFrontZ 到驾驶室前缘）
    {
        const float top = p.frontFrameTopY;
        mesh.box(0.0f, (p.frameFloorY + top) * 0.5f,
                 (p.frameFrontZ + p.cabFrontZ) * 0.5f,
                 p.frameWidth, top - p.frameFloorY, p.cabFrontZ - p.frameFrontZ,
                 p.bodyColor);
    }
    // 驾驶室下方全高车架
    mesh.box(0.0f, frameCY, (p.cabFrontZ + p.hingeZ) * 0.5f,
             p.frameWidth, frameH, p.hingeZ - p.cabFrontZ, p.bodyColor);
    // 后车架
    mesh.box(0.0f, frameCY, (p.hingeZ + p.frameRearZ) * 0.5f,
             p.frameWidth, frameH, p.frameRearZ - p.hingeZ, p.bodyColor);

    // 中央铰接销（竖直）
    mesh.cylinder(osg::Vec3(0.0f, p.frameFloorY - 0.22f, p.hingeZ),
                  osg::Vec3(0.0f, p.frameTopY + 0.22f, p.hingeZ),
                  0.32f, p.darkColor, 16);

    // 底梁：贯穿前后、略低于车架
    mesh.box(0.0f, p.frameFloorY - 0.18f,
             (p.frameFrontZ + p.frameRearZ) * 0.5f,
             p.frameWidth * 0.82f, 0.28f, p.frameRearZ - p.frameFrontZ,
             p.darkColor);

    // ---- 四个车轮 ----
    const float trackHalf = p.wheelTrack * 0.5f;
    for (int sx = -1; sx <= 1; sx += 2) {
        addWheel(mesh, sx * trackHalf, p.frontWheelZ, p);
        addWheel(mesh, sx * trackHalf, p.rearWheelZ, p);
    }

    // ---- 前轮挡泥板（黑色弧形板）----
    if (p.frontFenders) {
        for (int sx = -1; sx <= 1; sx += 2) {
            addFender(mesh, sx * trackHalf, p.frontWheelZ, p.wheelRadius,
                      p.wheelRadius + p.fenderGap,
                      p.wheelWidth + p.fenderExtraWidth,
                      p.fenderThickness, p.darkColor);
        }
    }

    // ---- 驾驶室：地板、顶棚、四柱、四面玻璃、座椅、方向盘 ----
    const float cabZ = (p.cabFrontZ + p.cabRearZ) * 0.5f;
    const float cabLen = p.cabRearZ - p.cabFrontZ;
    const float cabH = p.cabRoofY - p.cabFloorY;
    const float cabXHalf = p.cabWidth * 0.5f;

    mesh.box(0.0f, p.cabFloorY, cabZ, p.cabWidth + 2.0f * kGlassInsetX + 0.06f,
             kCabFloorThick, cabLen, p.bodyColor);
    mesh.box(0.0f, p.cabRoofY, cabZ, p.cabWidth + 2.0f * kCabRoofMargin,
             kCabRoofThick, cabLen + 2.0f * kCabRoofMargin, p.bodyColor);

    // 四角立柱
    const float pillar = p.cabPillarWidth;
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            mesh.box(sx * cabXHalf, (p.cabFloorY + p.cabRoofY) * 0.5f,
                     cabZ + sz * cabLen * 0.5f,
                     pillar, cabH, pillar, p.darkColor);
        }
    }
    // 玻璃四面（略内缩避免与立柱共面）
    const float gx = cabXHalf - kGlassInsetX;
    const float gy0 = p.cabFloorY + kGlassInsetYBot;
    const float gy1 = p.cabRoofY - kGlassInsetYTop;
    const float gz0 = p.cabFrontZ + kGlassInsetZ;
    const float gz1 = p.cabRearZ - kGlassInsetZ;
    mesh.quad(osg::Vec3(-gx, gy0, gz0), osg::Vec3(gx, gy0, gz0),
              osg::Vec3(gx, gy1, gz0), osg::Vec3(-gx, gy1, gz0), p.glassColor);
    mesh.quad(osg::Vec3(gx, gy0, gz1), osg::Vec3(-gx, gy0, gz1),
              osg::Vec3(-gx, gy1, gz1), osg::Vec3(gx, gy1, gz1), p.glassColor);
    mesh.quad(osg::Vec3(-gx, gy0, gz1), osg::Vec3(-gx, gy0, gz0),
              osg::Vec3(-gx, gy1, gz0), osg::Vec3(-gx, gy1, gz1), p.glassColor);
    mesh.quad(osg::Vec3(gx, gy0, gz0), osg::Vec3(gx, gy0, gz1),
              osg::Vec3(gx, gy1, gz1), osg::Vec3(gx, gy1, gz0), p.glassColor);

    // 车顶前部两盏工作灯
    for (int sx = -1; sx <= 1; sx += 2) {
        mesh.box(sx * kRoofLampX, p.cabRoofY + 0.09f, p.cabFrontZ + kRoofLampZBack,
                 0.26f, 0.06f, 0.16f, p.darkColor);
        mesh.box(sx * kRoofLampX, p.cabRoofY + 0.15f, p.cabFrontZ + kRoofLampZBack - 0.02f,
                 0.22f, 0.09f, 0.10f, p.lightColor);
    }

    // 座椅（靠后，深色）
    const float seatZ = cabZ + cabLen * kSeatZRatio;
    mesh.box(0.0f, p.cabFloorY + kSeatCushionY, seatZ, 0.72f, 0.16f, 0.62f, p.darkColor);
    mesh.box(0.0f, p.cabFloorY + kSeatBackY, seatZ + 0.30f,
             0.72f, 0.76f, 0.16f, p.darkColor);
    // 方向盘：竖杆 + 顶盘
    const float wheelZ = p.cabFrontZ + cabLen * kSteerZRatio;
    mesh.cylinder(osg::Vec3(0.0f, p.cabFloorY + 0.25f, wheelZ),
                  osg::Vec3(0.0f, p.cabFloorY + 0.95f, wheelZ - 0.10f),
                  0.05f, p.darkColor, 8);
    mesh.cylinder(osg::Vec3(0.0f, p.cabFloorY + 0.95f, wheelZ - 0.12f),
                  osg::Vec3(0.0f, p.cabFloorY + 0.95f, wheelZ - 0.08f),
                  0.26f, p.darkColor, 12);

    // ---- 发动机罩 ----
    const float hoodZ = (p.hoodFrontZ + p.hoodRearZ) * 0.5f;
    const float hoodLen = p.hoodRearZ - p.hoodFrontZ;
    const float hoodCY = (p.frameTopY + p.hoodTopY) * 0.5f;
    mesh.box(0.0f, hoodCY, hoodZ, p.frameWidth * 0.97f,
             p.hoodTopY - p.frameTopY, hoodLen, p.bodyColor);
    // 侧面散热格栅（几道深色竖条）
    for (int i = 0; i < static_cast<int>(kGrilleCount); ++i) {
        const float gz = p.hoodFrontZ + hoodLen * (kGrilleStart + kGrilleStep * i);
        for (int sx = -1; sx <= 1; sx += 2) {
            mesh.box(sx * (p.frameWidth * 0.5f + 0.012f), hoodCY, gz,
                     0.03f, (p.hoodTopY - p.frameTopY) * 0.62f, 0.07f,
                     p.darkColor);
        }
    }

    // ---- 后配重：上下两块黑色配重（参照图片）----
    {
        const float cwFront = p.hoodRearZ - kCwFrontOverlap;
        const float cwLen = p.counterweightZ - cwFront;
        // 下半部配重块：从车架底到车架顶上方一点
        const float lowerBottomY = p.frameFloorY;
        const float lowerTopY = p.frameTopY + kCwUpperTopInset;
        mesh.box(0.0f, (lowerBottomY + lowerTopY) * 0.5f, cwFront + cwLen * 0.5f,
                 p.frameWidth * 1.06f, lowerTopY - lowerBottomY, cwLen, p.darkColor);
        // 上半部配重块：略收窄，顶到 counterweightTopY
        const float upperBottomY = lowerTopY - 0.01f;
        const float upperTopY = p.counterweightTopY;
        mesh.box(0.0f, (upperBottomY + upperTopY) * 0.5f,
                 cwFront + cwLen * kCwUpperZRatio,
                 p.frameWidth * 1.02f, upperTopY - upperBottomY,
                 cwLen * kCwUpperLenRatio, p.darkColor);
    }

    // ---- 左右两个独立的动臂塔座（动臂根部夹在两塔座外侧）----
    {
        const float tz = (p.towerFrontZ + p.cabFrontZ) * 0.5f;
        const float tlen = p.cabFrontZ - p.towerFrontZ;
        const float ty0 = p.frontFrameTopY;
        const float ty1 = p.towerTopY;
        const float halfSpacing = p.towerSpacing * 0.5f;
        const float hw = p.towerWidth * 0.5f;
        const float lampY = ty0 + kLampOffsetY;
        for (int sx = -1; sx <= 1; sx += 2) {
            const float tx = sx * halfSpacing;
            // 塔座立柱
            mesh.box(tx, (ty0 + ty1) * 0.5f, tz, p.towerWidth,
                     ty1 - ty0, tlen, p.bodyColor);
            // 塔顶圆形凸台（动臂铰点中心）
            mesh.cylinderX(tx - hw, tx + hw, p.boomPinY, p.boomPinZ,
                           p.boomBossR, p.bodyColor, 18);
            // 塔座底部加强脚
            mesh.box(tx, ty0 + kTowerFootH * 0.5f, tz,
                     p.towerWidth + kTowerFootW, kTowerFootH, tlen + 0.10f,
                     p.bodyColor);
            // 塔座前脸工作灯
            mesh.box(tx, lampY, p.towerFrontZ - 0.035f, p.towerWidth * 0.9f,
                     0.16f, 0.07f, p.darkColor);
            mesh.box(tx, lampY, p.towerFrontZ - 0.075f, p.towerWidth * 0.72f,
                     0.11f, 0.03f, p.lightColor);
        }
        // 动臂铰点销（贯穿两塔座与动臂根部，半径与 LoaderBoom 的销一致）
        const float pinHalf = std::max(0.40f, halfSpacing + hw + 0.10f);
        mesh.cylinderX(-pinHalf, pinHalf, p.boomPinY, p.boomPinZ,
                       p.pinRadius, p.pinColor, 12);
    }

    // ---- 转斗油缸车架端锚点（塔座顶部靠驾驶室一侧）----
    {
        mesh.box(0.0f, p.tiltAnchorY - kTiltBracketH * 0.48f, p.tiltAnchorZ - 0.06f,
                 kTiltBracketW, kTiltBracketH, kTiltBracketD, p.bodyColor);
        mesh.cylinderX(-0.17f, 0.17f, p.tiltAnchorY, p.tiltAnchorZ,
                       0.060f, p.pinColor, 10);
    }

    // ---- 举升油缸车架端锚点（前车架两侧，低车架前方）----
    for (int sx = -1; sx <= 1; sx += 2) {
        const float ax = sx * p.liftAnchorX;
        mesh.box(ax, p.liftAnchorY - 0.12f, p.liftAnchorZ + 0.02f,
                 0.22f, 0.34f, 0.22f, p.darkColor);
        mesh.cylinderX(ax - 0.15f, ax + 0.15f, p.liftAnchorY, p.liftAnchorZ,
                       0.055f, p.pinColor, 10);
    }

    // ---- 驾驶室侧踏板 / 爬梯 ----
    for (int sx = -1; sx <= 1; sx += 2) {
        const float stepX = sx * (cabXHalf + 0.16f);
        for (int i = 0; i < 3; ++i) {
            mesh.box(stepX, p.frameFloorY + 0.18f + i * 0.34f,
                     p.cabRearZ - 0.30f, 0.42f, 0.06f, 0.34f, p.darkColor);
        }
    }

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
