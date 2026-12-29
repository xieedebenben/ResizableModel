#ifndef LOADER_BOOM_H
#define LOADER_BOOM_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * LoaderBoom — 装载机动臂（左右两块侧板 + 中部横管 + 摇臂铰点叉板支座）。
 *
 * 局部坐标约定（注意：与车身 LoaderBody 的 Y-up 不同，本类以动臂自身为轴）：
 *   X = 宽度方向（左右对称，两侧动臂板位于 X = ±boomWidth/2）
 *   Y = 臂长方向：framePin（车架铰点）在 Y = 0，bucketPin（铲斗主销）在 Y = boomLength
 *   Z = 拱高方向：动臂中部向 +Z 一侧拱起，摇臂铰点 bellPivot 也在 +Z 一侧
 *   原点 = framePin 连线中点。
 *
 * 本类绘制的销轴：
 *   - framePin：两侧动臂板外侧各一段短销（与 LoaderBody 的铰点销同轴对接）；
 *   - bucketPin：两侧动臂板外侧各一段短销；
 *   - bellPivot：穿过两块叉板的整根摇臂销（LoaderBell 不再重复绘制）。
 */
class LoaderBoom {
public:
    struct Params {
        // ---- 动臂参数 ----
        float boomLength               = 1.60f;   // 动臂长（framePin -> bucketPin）
        float framePinToBellPivot      = 0.90f;   // framePin 到摇臂铰点（动臂上）的距离
        float bucketPinToBellPivot     = 0.90f;   // bucketPin 到摇臂铰点的距离
        float boomWidth                = 0.80f;   // 两侧动臂板中心距（framePin/bucketPin 销长）
        float boomT                    = 0.03f;   // 动臂侧板/叉板板厚
        float bellT                    = 0.10f;   // 摇臂板厚（决定摇臂叉板的内侧间距）

        // ---- 颜色 ----
        osg::Vec4 bodyColor   = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 pinColor    = osg::Vec4(0.59f, 0.58f, 0.59f, 1.0f); // 轴销铸铁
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

    /** 根据参数构建动臂（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::ref_ptr<osg::Group> build(const LoaderBoom::Params& params);
};

#endif  // LOADER_BOOM_H
