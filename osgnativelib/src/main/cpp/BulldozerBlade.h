#ifndef BULLDOZER_BLADE_H
#define BULLDOZER_BLADE_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * BulldozerBlade — 参数化推土机铲刀（弧形推板 + 切削刃 + 侧板 + 背面加强筋 + 推杆耳座）。
 *
 * 局部坐标约定：
 *   原点 = 铲刀中心（装配时与 BulldozerPushArm 前端销的高度/前后位置对齐）
 *   X = 铲刀宽度方向（左右对称，±width/2）
 *   Y = 高度方向（上）
 *   Z = 前后方向（前 -> 后），凹面朝 -Z（前方）
 *
 * 只做最简单的实体绘制，不含液压油缸。
 */
class BulldozerBlade {
public:
    struct Params {
        float width           = 3.30f;  // 铲刀宽度（X）
        float height          = 1.15f;  // 铲刀高度（Y）
        float curvature       = 0.30f;  // 推板凹弧深度（Z）
        float plateThickness  = 0.05f;  // 推板厚度
        float sideWingWidth   = 0.12f;  // 两侧挡板前伸宽度
        float cuttingEdgeHeight = 0.12f;// 切削刃高度
        int   ribCount        = 4;      // 背面竖向加强筋数量
        float pushPinSpacing  = 1.70f;  // 左右推杆耳座中心距（与车身 pushPinX*2 对应）
        float mountPinRadius  = 0.06f;  // 推杆连接销半径

        osg::Vec4 bodyColor = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 edgeColor = osg::Vec4(0.59f, 0.58f, 0.59f, 1.0f);
        osg::Vec4 darkColor = osg::Vec4(0.10f, 0.11f, 0.13f, 1.0f);
        osg::Vec4 pinColor  = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建推土机铲刀（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // BULLDOZER_BLADE_H
