#include "LoaderBoom.h"

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"


bool LoaderBoom::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.boomLength <= 0.0f)           return fail("boomLength must be > 0");
    if (p.framePinToBellPivot <= 0.0f)  return fail("framePinToBellPivot must be > 0");
    if (p.bucketPinToBellPivot <= 0.0f) return fail("bucketPinToBellPivot must be > 0");
    if (p.boomWidth <= 0.0f)            return fail("boomWidth must be > 0");
    if (p.boomT <= 0.0f)                return fail("boomT must be > 0");
    if (p.bellT <= 0.0f)                return fail("bellT must be > 0");
    // 摇臂铰点三角形：任意两边之和 >= 第三边（留 1e-4 容差）
    const float eps = 1e-4f;
    if (p.framePinToBellPivot + p.bucketPinToBellPivot + eps < p.boomLength ||
        p.boomLength + p.framePinToBellPivot + eps < p.bucketPinToBellPivot ||
        p.boomLength + p.bucketPinToBellPivot + eps < p.framePinToBellPivot)
        return fail("boomLength / framePinToBellPivot / bucketPinToBellPivot violate the triangle inequality");
    // 两侧动臂板不能重叠
    if (2.0f * p.boomT >= p.boomWidth)
        return fail("boomT too large: side plates overlap (require 2*boomT < boomWidth)");
    // 摇臂铰点叉板必须位于两侧动臂板内侧（与 build() 中 cheekGap=0.02 对应）
    if (p.bellT * 0.5f + 0.02f + p.boomT >= p.boomWidth * 0.5f)
        return fail("bellT / boomT too large: bell cheeks exceed the boom width");
    return true;
}

osg::ref_ptr<osg::Group> LoaderBoom::build(const LoaderBoom::Params &p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "LoaderBoom", "invalid params: %s", why.c_str());
    }

    // ---- 摇臂连接点到framePin再到bucketPin的夹角 ----
    // 余弦定理：三边为 boomLength、framePinToBellPivot、bucketPinToBellPivot。
    // 若参数不满足三角不等式，余弦值会超出 [-1, 1] 使 acos 返回 NaN，NaN 顶点
    // 会让整个大臂渲染不出来，因此这里把余弦值 clamp 到合法区间并打印警告。
    const float fpb = p.framePinToBellPivot;
    const float bpb = p.bucketPinToBellPivot;
    const float cosDenom = 2.0f * p.boomLength * fpb;
    float cosAngle = 1.0f;   // 退化参数(长度为 0)时的保护值
    if (cosDenom > 1e-6f) {
        const float raw = (p.boomLength * p.boomLength + fpb * fpb - bpb * bpb)
                          / cosDenom;
        cosAngle = std::max(-1.0f, std::min(1.0f, raw));  // C++14：等价 std::clamp
        if (cosAngle != raw) {
            __android_log_print(ANDROID_LOG_WARN, "LoaderBoom",
                                "invalid boom triangle: boomLength=%.3f "
                                "framePinToBellPivot=%.3f bucketPinToBellPivot=%.3f "
                                "(cos=%.3f clamped to %.3f)",
                                p.boomLength, fpb, bpb, raw, cosAngle);
        }
    } else {
        __android_log_print(ANDROID_LOG_WARN, "LoaderBoom",
                            "degenerate boom params: boomLength=%.3f "
                            "framePinToBellPivot=%.3f",
                            p.boomLength, fpb);
    }
    const float angleRadBellPivot = std::acos(cosAngle);

    // ---- 派生尺寸 ----
    const float radius = p.boomLength * 0.05f;   // 动臂各销轴半径（与 LoaderBody2.pinRadius 默认一致）
    const float halfW = p.boomWidth * 0.5f;      // 两侧动臂板中心 X
    const float midY = p.boomLength * 0.5f;      // 动臂中点 Y
    const float humpZ = radius * 3.0f;           // 动臂中部拱起最高点 Z
    const float tubeZ = radius * 2.0f;           // 中部横管中心 Z

    // 两侧 framePin / bucketPin / 中部销位置
    const osg::Vec3 framePinLeft(-halfW, 0.0f, 0.0f);
    const osg::Vec3 framePinRight(halfW, 0.0f, 0.0f);
    const osg::Vec3 bucketPinLeft(-halfW, p.boomLength, 0.0f);
    const osg::Vec3 bucketPinRight(halfW, p.boomLength, 0.0f);
    const osg::Vec3 centerPinLeft(-halfW, midY, 0.0f);
    const osg::Vec3 centerPinRight(halfW, midY, 0.0f);
    // 摇臂铰点：位于 YZ 平面中线上（X=0），+Z 侧，绕 framePin 的极坐标
    const osg::Vec3 bellPivot(0.0f,
                              fpb * std::cos(angleRadBellPivot),
                              fpb * std::sin(angleRadBellPivot));

    ModelBuilder mesh;

    // ---- framePin 销端（动臂侧板外侧，与 LoaderBody 的铰点销同轴对接）----
    mesh.cylinderX(framePinLeft.x(), framePinLeft.x() - p.boomT,
                   framePinLeft.y(), framePinLeft.z(), radius, p.bodyColor, 24);
    mesh.cylinderX(framePinRight.x(), framePinRight.x() + p.boomT,
                   framePinRight.y(), framePinRight.z(), radius, p.bodyColor, 24);

    mesh.cylinderX(framePinLeft.x() + 0.001f, framePinLeft.x() - p.boomT - 0.001f,
                   framePinLeft.y(), framePinLeft.z(), radius * 0.8f, p.pinColor, 24);
    mesh.cylinderX(framePinRight.x() - 0.001f, framePinRight.x() + p.boomT + 0.001f,
                   framePinRight.y(), framePinRight.z(), radius * 0.8f, p.pinColor, 24);

    // ---- bucketPin 销端（动臂侧板外侧，连接铲斗耳板）----
    mesh.cylinderX(bucketPinLeft.x(), bucketPinLeft.x() - p.boomT,
                   bucketPinLeft.y(), bucketPinLeft.z(), radius, p.bodyColor, 24);
    mesh.cylinderX(bucketPinRight.x(), bucketPinRight.x() + p.boomT,
                   bucketPinRight.y(), bucketPinRight.z(), radius, p.bodyColor, 24);

    mesh.cylinderX(bucketPinLeft.x() + 0.001f, bucketPinLeft.x() - p.boomT - 0.001f,
                   bucketPinLeft.y(), bucketPinLeft.z(), radius * 0.8f, p.pinColor, 24);
    mesh.cylinderX(bucketPinRight.x() - 0.001f, bucketPinRight.x() + p.boomT + 0.001f,
                   bucketPinRight.y(), bucketPinRight.z(), radius * 0.8f, p.pinColor, 24);

    // ---- 左侧动臂板：两段四边形板（根部->中部拱起，中部->前端）----
    mesh.plate(osg::Vec3(framePinLeft.x() - p.boomT * 0.05f, framePinLeft.y(), framePinLeft.z() + radius),
               osg::Vec3(framePinLeft.x() - p.boomT * 0.05f, framePinLeft.y(), framePinLeft.z() - radius),
               osg::Vec3(centerPinLeft.x() - p.boomT * 0.05f, centerPinLeft.y(), centerPinLeft.z()),
               osg::Vec3(centerPinLeft.x() - p.boomT * 0.05f, centerPinLeft.y(), humpZ),
               p.boomT * 0.9f, p.bodyColor);
    mesh.plate(osg::Vec3(centerPinLeft.x() - p.boomT * 0.05f, centerPinLeft.y(), humpZ),
               osg::Vec3(centerPinLeft.x() - p.boomT * 0.05f, centerPinLeft.y(), centerPinLeft.z()),
               osg::Vec3(bucketPinLeft.x() - p.boomT * 0.05f, bucketPinLeft.y(), bucketPinLeft.z() - radius),
               osg::Vec3(bucketPinLeft.x() - p.boomT * 0.05f, bucketPinLeft.y(), bucketPinLeft.z() + radius),
               p.boomT * 0.9f, p.bodyColor);
    // ---- 右侧动臂板（顶点顺序镜像，保证板厚向外挤出）----
    mesh.plate(osg::Vec3(framePinRight.x() + p.boomT * 0.05f, framePinRight.y(), framePinRight.z() - radius),
               osg::Vec3(framePinRight.x() + p.boomT * 0.05f, framePinRight.y(), framePinRight.z() + radius),
               osg::Vec3(centerPinRight.x() + p.boomT * 0.05f, centerPinRight.y(), humpZ),
               osg::Vec3(centerPinRight.x() + p.boomT * 0.05f, centerPinRight.y(), centerPinRight.z()),
               p.boomT * 0.9f, p.bodyColor);
    mesh.plate(osg::Vec3(centerPinRight.x() + p.boomT * 0.05f, centerPinRight.y(), centerPinRight.z()),
               osg::Vec3(centerPinRight.x() + p.boomT * 0.05f, centerPinRight.y(), humpZ),
               osg::Vec3(bucketPinRight.x() + p.boomT * 0.05f, bucketPinRight.y(), bucketPinRight.z() + radius),
               osg::Vec3(bucketPinRight.x() + p.boomT * 0.05f, bucketPinRight.y(), bucketPinRight.z() - radius),
               p.boomT * 0.9f, p.bodyColor);

    // ---- 动臂中部横管（连接左右动臂板）----
    mesh.cylinderX(centerPinLeft.x(), centerPinRight.x(),
                   midY, tubeZ, radius, p.bodyColor, 24);

    // ---- 摇臂铰点支座：两块叉板夹住摇臂 ----
    // 摇臂板厚 bellT（x ∈ ±bellT/2），叉板内侧面在 ±(bellT/2 + gap)，
    // 叉板厚 boomT，因此摇臂板可在两叉板之间自由摆动而不与动臂相撞。
    const float cheekGap = 0.001f;
    const float cheekInner = p.bellT * 0.5f;   // 叉板内侧面 |x|
    const float cheekOuter = cheekInner + p.boomT;        // 叉板外侧面 |x|
    // 左叉板：x ∈ [-cheekOuter, -cheekInner]（绕序使挤出方向 +X）
    mesh.plate(osg::Vec3(-cheekOuter, bellPivot.y() - radius * 0.6f, bellPivot.z()),
               osg::Vec3(-cheekOuter, bellPivot.y() + radius * 0.6f, bellPivot.z()),
               osg::Vec3(-cheekOuter, midY + radius, tubeZ),
               osg::Vec3(-cheekOuter, midY - radius, tubeZ),
               p.boomT, p.bodyColor);
    // 右叉板：x ∈ [cheekInner, cheekOuter]（顶点顺序与左叉板相反，挤出方向 -X）
    mesh.plate(osg::Vec3(cheekOuter, bellPivot.y() + radius * 0.6f, bellPivot.z()),
               osg::Vec3(cheekOuter, bellPivot.y() - radius * 0.6f, bellPivot.z()),
               osg::Vec3(cheekOuter, midY - radius, tubeZ),
               osg::Vec3(cheekOuter, midY + radius, tubeZ),
               p.boomT, p.bodyColor);

    // ---- 摇臂铰点销：穿过两块叉板（外露 0.02m 销头），摇臂绕其转动 ----
    mesh.cylinderX(-(cheekOuter + cheekGap), cheekOuter + cheekGap,
                   bellPivot.y(), bellPivot.z(), radius * 0.6f, p.pinColor, 24);

    osg::ref_ptr<osg::Group> root = new osg::Group;
    root->addChild(mesh.node());
    return root.release();
}
