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
    if (p.width <= 0.0f || p.depth <= 0.0f || p.height <= 0.0f)
        return fail("width / depth / height must be > 0");
    if (p.plateThickness <= 0.0f) return fail("plateThickness must be > 0");
    if (p.mountWidth <= 0.0f || p.mountWidth > p.width)
        return fail("mountWidth must be within (0, width]");
    if (p.pinRadius <= 0.0f) return fail("pinRadius must be > 0");
    if (p.toothCount < 0) return fail("toothCount must not be negative");
    if (p.toothCount > 0) {
        if (p.toothLength <= 0.0f || p.toothWidth <= 0.0f)
            return fail("toothLength / toothWidth must be > 0");
        if (p.width < p.toothCount * p.toothWidth)
            return fail("width too small for toothCount teeth");
    }
    return true;
}

osg::Group* ExcavatorBucket::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "ExcavatorBucket",
                            "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float t = p.plateThickness;
    const float halfW = p.width * 0.5f;

    // 侧视轮廓关键点（均为 (y, z)，前方为 -Z）
    const osg::Vec2 backTop(0.10f, 0.12f);
    const osg::Vec2 backBottom(-p.height * 0.72f, 0.08f);
    const osg::Vec2 cutEdge(-p.height, -p.depth * 0.78f);
    const osg::Vec2 frontLip(-p.height * 0.25f, -p.depth);
    const osg::Vec2 topFront(0.10f, -p.depth * 0.45f);

    // ---- 左右侧板：五边形轮廓沿 X 挤出 ----
    const std::vector<osg::Vec2> sidePoly = {
        backTop, backBottom, cutEdge, frontLip, topFront};
    mesh.plateX(sidePoly, -halfW, -halfW + t, p.bodyColor);
    mesh.plateX(sidePoly, halfW - t, halfW, p.bodyColor);

    // ---- 背板 ----
    std::vector<osg::Vec3> backPath;
    backPath.push_back(osg::Vec3(0.0f, backTop.x(), backTop.y()));
    backPath.push_back(osg::Vec3(0.0f, backBottom.x(), backBottom.y()));
    mesh.beam(backPath, p.width - 2.0f * t, p.width - 2.0f * t, t, t, p.bodyColor);

    // ---- 弧形底板 + 前壁（从背板底经切削刃到斗口前缘）----
    std::vector<osg::Vec3> bottomPath;
    bottomPath.push_back(osg::Vec3(0.0f, backBottom.x(), backBottom.y()));
    bottomPath.push_back(osg::Vec3(0.0f, (backBottom.x() + cutEdge.x()) * 0.55f,
                                   (backBottom.y() + cutEdge.y()) * 0.55f - 0.04f));
    bottomPath.push_back(osg::Vec3(0.0f, cutEdge.x(), cutEdge.y()));
    bottomPath.push_back(osg::Vec3(0.0f, frontLip.x(), frontLip.y()));
    mesh.beam(bottomPath, p.width - 2.0f * t, p.width - 2.0f * t,
              t, t, p.bodyColor);

    // ---- 切削刃 ----
    std::vector<osg::Vec3> edgePath;
    edgePath.push_back(osg::Vec3(0.0f, cutEdge.x() + 0.04f, cutEdge.y() + 0.06f));
    edgePath.push_back(osg::Vec3(0.0f, cutEdge.x() - 0.03f, cutEdge.y() - 0.10f));
    mesh.beam(edgePath, p.width + 0.04f, p.width + 0.04f,
              0.05f, 0.05f, p.edgeColor);

    // ---- 斗齿：沿前下方伸出的圆锥 ----
    if (p.toothCount > 0) {
        const float toothR = p.toothWidth * 0.45f;
        const float interval = (p.toothCount <= 1)
                ? 0.0f : (p.width - p.toothWidth) / (p.toothCount - 1);
        for (int i = 0; i < p.toothCount; ++i) {
            const float x = (p.toothCount == 1)
                    ? 0.0f : -halfW + p.toothWidth * 0.5f + i * interval;
            const osg::Vec3 base(x, cutEdge.x() - 0.03f, cutEdge.y() - 0.10f);
            const osg::Vec3 tip(x, cutEdge.x() - 0.05f,
                                cutEdge.y() - 0.10f - p.toothLength);
            mesh.cone(base, tip, toothR, p.edgeColor, 8);
        }
    }

    // ---- 安装耳板与销轴（接手腕下销）----
    const float earHalf = p.mountWidth * 0.5f;
    // 矩形耳板：包住原点销孔，向下延伸到背板下部
    const float earR = p.pinRadius * 1.6f;
    const std::vector<osg::Vec2> earPoly = {
        osg::Vec2(earR, earR),
        osg::Vec2(earR, -earR),
        osg::Vec2(-0.42f, -earR),
        osg::Vec2(-0.42f, earR)};
    for (int sx = -1; sx <= 1; sx += 2) {
        const float x = sx * earHalf;
        mesh.plateX(earPoly, x - t * 0.8f, x + t * 0.8f, p.bodyColor);
    }
    mesh.cylinderX(-earHalf - t - 0.02f, earHalf + t + 0.02f,
                   0.0f, 0.0f, p.pinRadius, p.pinColor, 16);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
