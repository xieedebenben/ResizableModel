#ifndef EXCAVATOR_HYDRAULIC_WRIST_H
#define EXCAVATOR_HYDRAULIC_WRIST_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * ExcavatorHydraulicWrist — 参数化挖掘机液压手腕（回转/快换连接头，简化外形）。
 *
 * 用一个竖直回转筒体 + 上下叉耳 + 上下销轴表达液压手腕的整体轮廓，
 * 上销接小臂前端，下销接铲斗/倾斜手腕；不绘制油缸、油管与内部液压结构。
 *
 * 局部坐标约定：
 *   原点 = 上销中心（装配时与 ExcavatorStick 前端销重合）
 *   X = 宽度方向（销轴沿 X）
 *   Y = 高度方向（上），下销在 Y = -length
 *   Z = 前后方向（前 -> 后），前方为 -Z
 */
class ExcavatorHydraulicWrist {
public:
    struct Params {
        float length         = 0.45f;  // 上销到下销的总高度
        float topPinWidth    = 0.40f;  // 上叉耳两板中心距
        float lowerPinWidth  = 0.36f;  // 下快换叉耳两板中心距
        float housingRadius  = 0.18f;  // 回转筒体半径
        float housingHeight  = 0.20f;  // 回转筒体高度
        float plateThickness = 0.04f;  // 耳板厚
        float pinRadius      = 0.055f; // 上下销半径

        osg::Vec4 bodyColor   = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 housingColor = osg::Vec4(0.22f, 0.23f, 0.25f, 1.0f);
        osg::Vec4 pinColor    = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建液压手腕（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // EXCAVATOR_HYDRAULIC_WRIST_H
