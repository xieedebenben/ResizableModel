#ifndef EXCAVATOR_BOOM_H
#define EXCAVATOR_BOOM_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * ExcavatorBoom — 参数化挖掘机大臂（动臂，两片折弯侧板 + 横管 + 两端销轴）。
 *
 * 局部坐标约定：
 *   原点 = 大臂根部铰点（装配时与 ExcavatorBody 的 boomFoot 重合）
 *   X = 宽度方向（左右对称，两侧板位于 X = ±width/2）
 *   Y = 高度方向（上），前端销在 Y = tipRiseY
 *   Z = 前后方向（前 -> 后），前方为 -Z，前端销在 Z = -tipReachZ
 * 中部按 archHeight 向上拱起，形成挖掘机大臂典型的弯折外形。
 *
 * 仅绘制结构件与销轴，不含动臂油缸。
 */
class ExcavatorBoom {
public:
    struct Params {
        float tipReachZ     = 4.50f;  // 根部销到前端销的前向距离（Z = -tipReachZ）
        float tipRiseY      = 2.20f;  // 前端销相对根部销的高度
        float archHeight    = 0.85f;  // 大臂中部拱起高度
        float width         = 0.60f;  // 两侧板中心距
        float plateThickness = 0.04f; // 侧板板厚（X 方向）
        float sidePlateHeight = 0.42f;// 侧板截面高度（YZ 平面法向）
        float pinRadius     = 0.075f; // 两端销轴半径
        float crossTubeRadius = 0.09f;// 中部横管半径

        osg::Vec4 bodyColor = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 pinColor  = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建大臂（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // EXCAVATOR_BOOM_H
