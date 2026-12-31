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
        float radius           = 0.60f;  // 钢轮半径
        float width            = 1.70f;  // 钢轮宽度（X）

        osg::Vec4 drumColor = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
        osg::Vec4 darkColor = osg::Vec4(0.10f, 0.11f, 0.13f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建压路机钢轮（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // ROLLER_DRUM_H
