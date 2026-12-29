//
// Created by 10414 on 2026/12/24.
//

#ifndef OSGANDROIDDEMO_GNSSANTENNA_H
#define OSGANDROIDDEMO_GNSSANTENNA_H

#include <string>

#include <osg/Group>
#include <osg/Vec3>
#include <osg/Vec4>

/**
 * GnssAntenna — 参数化 GNSS 天线（底座 + 立杆 + 天线罩 + 顶部锥盖）。
 *
 * 局部坐标约定（与整车/车身一致，Y-up）：
 *   X、Z = 天线截面平面（同心圆，圆心在 X=0、Z=0）
 *   Y = 向上（底座底面在 Y=0，自下而上依次为 底座 -> 立杆 -> 天线罩）
 */
class GnssAntenna {
public:
    struct Params {
        float radius      = 0.075f;  // 天线罩半径
        float height      = 0.06f;   // 天线罩总高度
        float poleRadius  = 0.015f;  // 立杆半径
        float poleHeight  = 0.10f;   // 立杆高度（不含底座）
        float baseRadius  = 0.05f;   // 底座半径
        float baseHeight  = 0.01f;   // 底座高度；<= 0 时不绘制底座

        // ---- 颜色 ----
        osg::Vec4 topColor    = osg::Vec4(1.00f, 1.00f, 1.00f, 1.0f); // 顶部锥盖白
        osg::Vec4 bodyColor   = osg::Vec4(0.80f, 0.80f, 0.80f, 1.0f); // 天线罩灰白
        osg::Vec4 poleColor   = osg::Vec4(0.60f, 0.60f, 0.60f, 1.0f); // 立杆灰
        osg::Vec4 baseColor   = osg::Vec4(0.20f, 0.20f, 0.20f, 1.0f); // 底座/胶条黑
    };

    /**
     * 参数合理性检查（只做校验，不修改参数、不创建几何）。
     *
     * 检查尺寸非零/为正数、角度范围、几何关系（如三角不等式、点是否落在
     * 合理区间、宽度是否超限等）是否满足建模前提。
     *
     * @param params 待检查的参数。
     * @param reason 可选输出：参数不合法时写入第一条不合法原因（UTF-8）。
     * @return true 参数合法；false 存在不合法参数（详见 reason）。
     */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建天线（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const GnssAntenna::Params& params);
};

#endif //OSGANDROIDDEMO_GNSSANTENNA_H
