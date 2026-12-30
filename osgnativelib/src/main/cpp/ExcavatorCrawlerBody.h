#ifndef EXCAVATOR_BODY_H
#define EXCAVATOR_BODY_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * ExcavatorCrawlerBody — 参数化挖掘机车身（履带底盘 + 回转支承 + 上车平台 + 驾驶室 + 机罩配重 + 大臂根部支座）。
 *
 * 局部坐标约定（与 LoaderBody 一致，Y-up）：
 *   X = 车宽方向（左右）
 *   Y = 高度方向（上），履带接地面为 Y = 0
 *   Z = 前后方向（前 -> 后），前方为 -Z，原点在回转中心地面投影处
 * 大臂根部铰点 boomFoot 位于 (0, boomFootY, boomFootZ)，装配 ExcavatorBoom 时
 * 把其原点平移到该点即可；其余部件依次按各自铰点串接。
 *
 * 只做最简单的实体绘制，不含任何油缸/液压管路。
 */
class ExcavatorCrawlerBody {
public:
    struct Params {
//        // ---- 履带底盘 ----
//        float trackLength   = 4.20f;   // 履带总长（Z）
//        float trackWidth    = 0.60f;   // 单条履带板宽（X）
//        float trackHeight   = 0.85f;   // 履带总高（Y）
//        float trackGauge    = 2.20f;   // 左右履带中心距
//        float sprocketRadius = 0.38f;  // 驱动轮/导向轮半径
//        int   trackSides    = 16;      // 驱动轮圆周细分
//
//        // ---- 上车平台 ----
//        float platformFrontZ = -1.10f;
//        float platformRearZ  =  1.60f;
//        float platformWidth  =  2.35f;
//        float platformBottomY = 1.00f;
//        float platformTopY   =  1.35f;
//        float slewRadius     =  0.70f; // 回转支承半径
//
//        // ---- 驾驶室（上车左前方）----
//        float cabOffsetX = -0.60f;
//        float cabFrontZ  = -0.90f;
//        float cabRearZ   =  0.25f;
//        float cabWidth   =  0.95f;
//        float cabFloorY  =  1.35f;
//        float cabRoofY   =  2.95f;
//
//        // ---- 机罩 / 配重 ----
//        float hoodFrontZ     = 0.25f;
//        float hoodRearZ      = 1.50f;
//        float hoodTopY       = 2.55f;
//        float counterweightRearZ = 1.85f;
//        float counterweightTopY  = 2.15f;
//
//        // ---- 大臂根部铰点 ----
//        float boomFootY     = 1.85f;
//        float boomFootZ     = -0.95f;
//        float boomFootWidth = 0.60f;  // 左右支座耳板中心距
//        float pinRadius     = 0.075f;

        osg::Vec4 bodyColor  = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 darkColor  = osg::Vec4(0.10f, 0.11f, 0.13f, 1.0f);
        osg::Vec4 glassColor = osg::Vec4(0.42f, 0.50f, 0.60f, 1.0f);
        osg::Vec4 pinColor   = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建挖掘机车身，返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // EXCAVATOR_BODY_H
