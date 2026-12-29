#ifndef EXCAVATOR_STICK_H
#define EXCAVATOR_STICK_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * ExcavatorStick — 参数化挖掘机小臂（斗杆，两片侧板 + 横管 + 两端销轴）。
 *
 * 局部坐标约定：
 *   原点 = 小臂与大臂前端的铰点（装配时与 ExcavatorBoom 的前端销重合）
 *   X = 宽度方向（左右对称，两侧板位于 X = ±width/2）
 *   Y = 高度方向（上），前端销在 Y = -tipDropY
 *   Z = 前后方向（前 -> 后），前方为 -Z，前端销在 Z = -tipReachZ
 *
 * 仅绘制结构件与销轴，不含斗杆油缸。
 */
class ExcavatorStick {
public:
    struct Params {
        float tipReachZ      = 2.60f;  // 两端销的前向距离（Z = -tipReachZ）
        float tipDropY       = 2.20f;  // 前端销相对后端销的下降量
        float width          = 0.50f;  // 两侧板中心距
        float plateThickness = 0.035f; // 侧板板厚（X 方向）
        float sidePlateHeight = 0.34f; // 侧板截面高度
        float pinRadius      = 0.065f; // 两端销轴半径
        float crossTubeRadius = 0.075f;// 中部横管半径

        osg::Vec4 bodyColor = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 pinColor  = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建小臂（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // EXCAVATOR_STICK_H
