#ifndef ROLLER_BODY_H
#define ROLLER_BODY_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * RollerBody — 参数化压路机车身（后轮 + 后桥 + 车架 + 驾驶室 + 机罩 + 前叉架铰座）。
 *
 * 局部坐标约定（与 LoaderBody 一致，Y-up）：
 *   X = 车宽方向（左右）
 *   Y = 高度方向（上），后轮接地面为 Y = 0
 *   Z = 前后方向（前 -> 后），前方为 -Z，原点在车身中部地面投影处
 * 压路机前部的钢轮（辊筒）由 RollerDrum 单独建模，车身只提供前叉架的
 * 两个铰点：位于 (±hingeX, hingeY, hingeZ)，装配 RollerDrum 时把其原点
 * 平移到 (0, drumRadius, hingeZ - forkPivotZ) 即可使叉架销孔对齐。
 *
 * 只做最简单的实体绘制，不含任何液压/振动部分。
 */
class RollerBody {
public:
    struct Params {
        // ---- 后轮 / 后桥 ----
        float rearWheelZ      =  1.55f;  // 后轮轴 Z
        float rearWheelRadius =  0.55f;  // 后轮半径（轮心 Y = 半径）
        float rearWheelWidth  =  0.36f;  // 后轮宽度（X）
        float rearWheelTrack  =  1.74f;  // 左右后轮中心距
        int   rearWheelSides  =  14;     // 后轮圆周细分

        // ---- 车架 ----
        float frameFrontZ  = -0.45f;
        float frameRearZ   =  2.30f;
        float frameWidth   =  0.90f;
        float frameBottomY =  0.85f;
        float frameTopY    =  1.25f;

        // ---- 驾驶室 / 机罩 ----
        float cabFrontZ  = -0.85f;
        float cabRearZ   =  0.55f;
        float cabWidth   =  1.35f;
        float cabFloorY  =  1.25f;
        float cabRoofY   =  2.95f;
        float hoodFrontZ =  0.55f;
        float hoodRearZ  =  2.25f;
        float hoodWidth  =  1.30f;
        float hoodTopY   =  2.25f;

        // ---- 前叉架铰点（左右对称）----
        float hingeX    =  0.94f;
        float hingeY    =  0.95f;
        float hingeZ    = -0.75f;
        float pinRadius =  0.06f;

        osg::Vec4 bodyColor  = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 darkColor  = osg::Vec4(0.10f, 0.11f, 0.13f, 1.0f);
        osg::Vec4 glassColor = osg::Vec4(0.42f, 0.50f, 0.60f, 1.0f);
        osg::Vec4 rimColor   = osg::Vec4(0.85f, 0.86f, 0.88f, 1.0f);
        osg::Vec4 pinColor   = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建压路机车身，返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // ROLLER_BODY_H
