#ifndef BULLDOZER_BODY_H
#define BULLDOZER_BODY_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * BulldozerBody — 参数化推土机车身（履带底盘 + 车架 + 驾驶室 + 机罩 + 后配重 + 推杆铰座）。
 *
 * 局部坐标约定（与 LoaderBody 一致，Y-up）：
 *   X = 车宽方向（左右）
 *   Y = 高度方向（上），履带接地面为 Y = 0
 *   Z = 前后方向（前 -> 后），前方为 -Z，原点在车架中部地面投影处
 * 推杆车架端铰点在 (±pushPinX, pushPinY, pushPinZ)，装配 BulldozerPushArm 时
 * 把推杆原点平移到对应铰点即可。
 *
 * 只做最简单的实体绘制，不含任何液压部分。
 */
class BulldozerBody {
public:
    struct Params {
        // ---- 履带底盘 ----
        float trackLength    = 4.40f;  // 履带总长（Z）
        float trackWidth     = 0.65f;  // 单条履带板宽（X）
        float trackHeight    = 0.90f;  // 履带总高（Y）
        float trackGauge     = 2.10f;  // 左右履带中心距
        float sprocketRadius = 0.40f;  // 驱动轮/导向轮半径
        int   trackSides     = 16;

        // ---- 车架 ----
        float frameFrontZ  = -2.00f;
        float frameRearZ   =  2.10f;
        float frameWidth   =  2.10f;
        float frameBottomY =  1.00f;
        float frameTopY    =  1.35f;

        // ---- 驾驶室 / 机罩 / 配重 ----
        float cabOffsetX = 0.0f;
        float cabFrontZ  = -0.20f;
        float cabRearZ   = 1.10f;
        float cabWidth   = 1.50f;
        float cabFloorY  = 1.35f;
        float cabRoofY   = 3.05f;
        float hoodFrontZ = -1.95f;
        float hoodRearZ  = -0.20f;
        float hoodTopY   = 2.15f;
        float counterweightRearZ = 2.35f;

        // ---- 推杆车架端铰点 ----
        float pushPinX  = 0.85f;
        float pushPinY  = 1.05f;
        float pushPinZ  = -1.65f;
        float pinRadius = 0.06f;

        osg::Vec4 bodyColor  = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 darkColor  = osg::Vec4(0.10f, 0.11f, 0.13f, 1.0f);
        osg::Vec4 glassColor = osg::Vec4(0.42f, 0.50f, 0.60f, 1.0f);
        osg::Vec4 pinColor   = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建推土机车身，返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // BULLDOZER_BODY_H
