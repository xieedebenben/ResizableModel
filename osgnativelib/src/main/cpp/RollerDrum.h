#ifndef ROLLER_DRUM_H
#define ROLLER_DRUM_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * RollerDrum — 参数化压路机钢轮（辊筒 + 两端轴承座 + 左右叉架侧板 + 铰接销 + 刮泥板）。
 *
 * 局部坐标约定：
 *   原点 = 钢轮轴线中心（装配时放在车身高度的 drumRadius 处，使钢轮刚好触地）
 *   X = 钢轮宽度方向（左右对称，辊筒面为 ±drumWidth/2）
 *   Y = 高度方向（上）
 *   Z = 前后方向（前 -> 后），前方为 -Z
 * 叉架铰点（与 RollerBody 的铰座对齐）位于局部坐标：
 *   (±(drumWidth/2 + forkGap + forkPlateThickness/2),
 *     forkPivotY, forkPivotZ)
 *
 * 只做最简单的实体绘制，不含液压/振动部分。
 */
class RollerDrum {
public:
    struct Params {
        float drumRadius           = 0.60f;  // 钢轮半径
        float drumWidth            = 1.70f;  // 钢轮宽度（X）
        int   drumSides            = 28;     // 钢轮圆周细分
        float forkGap              = 0.05f;  // 叉架侧板与钢轮端面的间隙
        float forkPlateThickness   = 0.08f;  // 叉架侧板厚度（X）
        float forkPlateHalfWidth   = 0.11f;  // 叉架侧板沿臂方向的半宽
        float forkPivotY           = 0.35f;  // 铰接销相对钢轮轴心的 Y 偏移
        float forkPivotZ           = 0.90f;  // 铰接销相对钢轮轴心的 Z 偏移
        float pivotPinRadius       = 0.06f;  // 铰接销半径
        float axleRadius           = 0.07f;  // 钢轮中心轴半径
        float hubRadius            = 0.15f;  // 端部轴承座半径
        float scraperThickness     = 0.04f;  // 刮泥板厚度

        osg::Vec4 drumColor = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
        osg::Vec4 bodyColor = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 darkColor = osg::Vec4(0.10f, 0.11f, 0.13f, 1.0f);
        osg::Vec4 pinColor  = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建压路机钢轮（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // ROLLER_DRUM_H
