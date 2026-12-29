#ifndef GRADER_BLADE_H
#define GRADER_BLADE_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * GraderBlade — 参数化平地机铲刀（弧形刮板 + 切削刃 + 端刃 + 背面加强筋 + 安装座）。
 *
 * 局部坐标约定：
 *   原点 = 铲刀安装中心（装配时与 GraderBody 的牵引架前端 circle 铰点重合）
 *   X = 铲刀长度方向（左右对称，±width/2）
 *   Y = 高度方向（上）
 *   Z = 前后方向（前 -> 后），凹面朝 -Z（前方）
 *
 * 只做最简单的实体绘制，不含液压变角/升降油缸。
 */
class GraderBlade {
public:
    struct Params {
        float width             = 3.70f;  // 铲刀总长（X）
        float height            = 0.65f;  // 铲刀高度（Y）
        float curvature         = 0.12f;  // 刮板凹弧深度（Z）
        float plateThickness    = 0.04f;  // 刮板厚度
        float cuttingEdgeHeight = 0.10f;  // 切削刃高度
        int   ribCount          = 3;      // 背面竖向加强筋数量
        float mountPinRadius    = 0.06f;  // 安装销半径

        osg::Vec4 bodyColor = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 edgeColor = osg::Vec4(0.59f, 0.58f, 0.59f, 1.0f);
        osg::Vec4 darkColor = osg::Vec4(0.10f, 0.11f, 0.13f, 1.0f);
        osg::Vec4 pinColor  = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建平地机铲刀（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // GRADER_BLADE_H
