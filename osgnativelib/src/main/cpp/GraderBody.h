#ifndef GRADER_BODY_H
#define GRADER_BODY_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * GraderBody — 参数化平地机车身（六轮车架 + 前转向轴 + 后串联双轴 + 驾驶室 + 机罩 + 牵引架）。
 *
 * 局部坐标约定（与 LoaderBody 一致，Y-up）：
 *   X = 车宽方向（左右）
 *   Y = 高度方向（上），轮胎接地面为 Y = 0
 *   Z = 前后方向（前 -> 后），前方为 -Z，原点在车架中部地面投影处
 * 牵引架前端 circle 铰点在 (0, drawbarY, drawbarFrontZ)，装配 GraderBlade 时
 * 把铲刀原点平移到该点即可。
 *
 * 只做最简单的实体绘制，不含任何液压部分。
 */
class GraderBody {
public:
    struct Params {
        // ---- 车轮/车轴 ----
        float frontAxleZ = -2.60f;  // 前转向轴 Z
        float midAxleZ   =  2.30f;  // 后串联前轴 Z
        float rearAxleZ  =  3.55f;  // 后串联后轴 Z
        float wheelRadius = 0.55f;  // 轮胎半径（轮心 Y = 半径）
        float wheelWidth  = 0.35f;  // 轮胎宽度（X）
        float wheelTrack  = 1.90f;  // 左右轮中心距
        int   wheelSides  = 14;     // 车轮圆周细分

        // ---- 车架 ----
        float frameFrontZ  = -3.80f;
        float frameRearZ   =  4.20f;
        float frameWidth   =  0.70f;
        float frameBottomY =  0.85f;
        float frameTopY    =  1.20f;

        // ---- 驾驶室 / 机罩 ----
        float cabFrontZ  = 0.50f;
        float cabRearZ   = 1.95f;
        float cabWidth   = 1.30f;
        float cabFloorY  = 1.20f;
        float cabRoofY   = 2.90f;
        float hoodFrontZ = -2.10f;
        float hoodRearZ  = 0.50f;
        float hoodWidth  = 1.20f;
        float hoodTopY   = 2.20f;

        // ---- 牵引架（前方铲刀安装点）----
        float drawbarFrontZ = -5.20f;
        float drawbarY      = 0.70f;
        float circleRadius  = 0.32f;

        osg::Vec4 bodyColor  = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 darkColor  = osg::Vec4(0.10f, 0.11f, 0.13f, 1.0f);
        osg::Vec4 glassColor = osg::Vec4(0.42f, 0.50f, 0.60f, 1.0f);
        osg::Vec4 rimColor   = osg::Vec4(0.85f, 0.86f, 0.88f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建平地机车身，返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // GRADER_BODY_H
