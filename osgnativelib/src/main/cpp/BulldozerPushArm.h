#ifndef BULLDOZER_PUSH_ARM_H
#define BULLDOZER_PUSH_ARM_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * BulldozerPushArm — 参数化推土机推杆（单根，连接车架侧铰点与铲刀背面耳座）。
 *
 * 左右各实例化一根：把本类原点分别平移到 BulldozerBody 的
 * (±pushPinX, pushPinY, pushPinZ) 即可。
 *
 * 局部坐标约定：
 *   原点 = 车架侧铰点
 *   X = 厚度方向（销轴沿 X）
 *   Y = 高度方向（上），前端销在 Y = -dropY
 *   Z = 前后方向（前 -> 后），前方为 -Z，前端销在 Z = -armLength
 *
 * 只做最简单的实体绘制，不含液压油缸。
 */
class BulldozerPushArm {
public:
    struct Params {
        float armLength      = 2.00f;  // 两端铰点前向距离（Z = -armLength）
        float dropY          = 0.25f;  // 前端相对后端下降量
        float width          = 0.14f;  // 推杆截面宽（X）
        float height         = 0.22f;  // 推杆截面高
        float pinRadius      = 0.06f;  // 两端销半径
        float crossTubeRadius = 0.075f;// 加强横管/端部凸台半径

        osg::Vec4 bodyColor = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 pinColor  = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建单根推杆（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // BULLDOZER_PUSH_ARM_H
