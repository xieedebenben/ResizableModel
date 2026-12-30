#ifndef EXCAVATOR_BUCKET_H
#define EXCAVATOR_BUCKET_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * ExcavatorBucket — 参数化挖掘机铲斗（左右侧板 + 背板 + 弧形底板 + 切削刃 + 斗齿 + 安装耳板）。
 *
 * 局部坐标约定：
 *   原点 = 铲斗顶部安装销中心（接 ExcavatorTiltWrist / ExcavatorHydraulicWrist 下销）
 *   X = 斗宽方向（左右对称，±width/2）
 *   Y = 高度方向（上），斗底在 -Y 侧
 *   Z = 前后方向（前 -> 后），前方为 -Z，斗口朝前上方
 *
 * 只做最简单的外形绘制，不含任何液压管路。
 */
class ExcavatorBucket {
public:
    struct Params {
        float width           = 1.05f;   // 斗宽（X）
        float length          = 1.50f;   // 斗高（Y 方向）
        float kdepth          = 0.95f;   // 斗深（产尖到k点距离）
        float mountLength     = 0.36f;   // 前后安装销中心距
        float thickness       = 0.02f;   // 板厚 t（斗体板与耳板通用）

        float angleDegPin     = 108.0f;  // 产尖到主安装轴到前安装轴角度
        float angleDegK       = 108.0f;  // 主安装轴到产尖到K点角度

        int   toothCount      = 5;       // 斗齿数 （0 表示不画齿）
        float toothLength     = 0.10f;   // 斗齿前伸长度
        float toothWidth      = 0.10f;   // 单齿宽度
        float toothHeight     = 0.04f;   // 单齿根部高度

        osg::Vec4 bodyColor = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 edgeColor = osg::Vec4(0.59f, 0.58f, 0.59f, 1.0f);
        osg::Vec4 pinColor  = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建铲斗（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // EXCAVATOR_BUCKET_H
