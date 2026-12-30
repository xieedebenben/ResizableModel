#ifndef EXCAVATOR_BOOM_H
#define EXCAVATOR_BOOM_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * ExcavatorBoom — 参数化挖掘机大臂（动臂，两片折弯侧板 + 横管 + 两端销轴）。
 *
 * 局部坐标约定：
 *   原点 = 大臂根部铰点（装配时与 ExcavatorCrawlerBody 的 boomFoot 重合）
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
        float length        = 4.50f;  // 大臂长度(根部销到前端销的前向距离)
        float length1       = 0.0f;   // 大臂根部销到中间液压销长度; 如果是0则根据弯角计算
        float length2       = 0.0f;   // 大臂前端销到中间液压销长度; 如果是0则根据弯角计算
        float angleDegBend  = 125.0f; // 大臂弯角(110°至140°之间)
        float lengthRate    = 1.2f;   // length2 / length1;

        osg::Vec4 bodyColor = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 pinColor  = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建大臂（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // EXCAVATOR_BOOM_H
