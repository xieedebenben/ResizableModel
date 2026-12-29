#ifndef EXCAVATOR_TILT_WRIST_H
#define EXCAVATOR_TILT_WRIST_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * ExcavatorTiltWrist — 参数化挖掘机倾斜手腕（倾斜快换接头，简化外形）。
 *
 * 由上叉耳、中间横向倾转销、下叉耳与上下连接销组成，表达倾斜手腕的
 * 铰接结构；不绘制液压油缸与油管。
 *
 * 局部坐标约定：
 *   原点 = 上销中心（装配时接小臂前端或 ExcavatorHydraulicWrist 下销）
 *   X = 宽度方向（销轴沿 X，倾转铰轴亦沿 X）
 *   Y = 高度方向（上），倾转销在 Y = tiltPivotY，下销在 Y = -length
 *   Z = 前后方向（前 -> 后），前方为 -Z
 */
class ExcavatorTiltWrist {
public:
    struct Params {
        float length         = 0.42f;   // 上销到下销的总高度
        float tiltPivotY     = -0.20f;  // 中间倾转销高度（负值）
        float width          = 0.42f;   // 两侧叉耳中心距
        float plateThickness = 0.04f;   // 耳板厚
        float pinRadius      = 0.055f;  // 各销轴半径
        float tiltPinRadius  = 0.075f;  // 中间倾转销半径

        osg::Vec4 bodyColor = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 pinColor  = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建倾斜手腕（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // EXCAVATOR_TILT_WRIST_H
