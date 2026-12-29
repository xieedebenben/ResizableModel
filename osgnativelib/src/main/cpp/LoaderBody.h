#ifndef LOADER_BODY_H
#define LOADER_BODY_H

#include <string>

#include <osg/Group>
#include <osg/Vec3>
#include <osg/Vec4>

/**
 * LoaderBody — 参数化装载机车身（底盘 + 驾驶室 + 机罩 + 配重 + 四轮 + 动臂塔座）。
 *
 * 局部坐标约定（整车/车身采用 OSG 默认 Y-up）：
 *   X = 车宽方向（左右）
 *   Y = 高度方向（上），轮胎接地面为 Y = 0
 *   Z = 前后方向（前 -> 后），车身主体在 Z≈3.9~9.9
 * 注意：LoaderBucket / LoaderBoom / LoaderBell / LoaderLink 等部件各自使用
 * 以自身铰点为原点的局部坐标（见各自头文件），装配时需按铰点做矩阵变换。
 *
 * 对照参考图：整机亮黄涂装；驾驶室正前方是左右两个独立的动臂塔座（塔顶为动臂后铰点，
 * 两塔座支点中心的距离由 towerSpacing 控制，塔座前脸带工作灯），塔顶后方是转斗油缸锚点，
 * 前车架两侧是举升油缸锚点，前轮上方带黑色挡泥板。
 * 塔座铰点 boomPin、油缸锚点 tiltAnchor/liftAnchor 的默认值与 LoaderBoom / 油缸
 * 装配参数对齐（当前是人工约定，改动时需同步两边）。
 * 只依赖 osg 核心库，所有几何由尺寸参数过程式生成。
 */
class LoaderBody {
public:
    struct Params {
        // ---- 主车架 ----
        float frameFrontZ    = 3.90f;   // 前车架前端 Z
        float frameRearZ     = 9.60f;   // 后车架后端 Z
        float frameWidth     = 2.35f;   // 车架宽（左右）
        float frameFloorY    = 1.10f;   // 车架底梁离地高度
        float frameTopY      = 2.25f;   // 车架顶面高度
        float frontFrameTopY = 1.85f;   // 塔座前方低车架顶面高度（给举升油缸让位）
        float hingeZ         = 6.20f;   // 前后车架中央铰接 Z

        // ---- 车轮 ----
        float wheelTrack     = 2.70f;   // 左右轮中心距
        float frontWheelZ    = 5.05f;   // 前轮中心 Z
        float rearWheelZ     = 8.45f;   // 后轮中心 Z
        float wheelRadius    = 1.15f;   // 轮胎半径（轮心 Y = 半径）
        float wheelWidth     = 0.72f;   // 轮胎宽度（轴向 X）
        float rimRadius      = 0.62f;   // 轮毂半径
        int   wheelSides     = 18;      // 轮胎圆周细分
        bool  frontFenders   = true;    // 前轮黑色挡泥板
        float fenderGap          = 0.10f;  // 挡泥板内表面与轮胎的间隙
        float fenderThickness    = 0.055f; // 挡泥板厚度（沿径向）
        float fenderExtraWidth   = 0.04f;  // 挡泥板相对轮胎每侧加宽量

        // ---- 驾驶室 ----
        float cabFrontZ      = 5.25f;   // 驾驶室前缘 Z
        float cabRearZ       = 7.05f;   // 驾驶室后缘 Z
        float cabWidth       = 1.95f;   // 驾驶室宽
        float cabFloorY      = 2.30f;   // 驾驶室地板高度
        float cabRoofY       = 4.45f;   // 驾驶室顶高度
        float cabPillarWidth = 0.11f;   // 驾驶室四角立柱截面边长

        // ---- 机罩 / 配重 ----
        float hoodFrontZ     = 7.05f;   // 发动机罩前缘 Z
        float hoodRearZ      = 9.15f;   // 发动机罩后缘 Z
        float hoodTopY       = 3.95f;   // 机罩顶高度
        float counterweightZ = 9.85f;   // 后配重最远端 Z（黑色大配重块）
        float counterweightTopY = 3.43f;// 后配重顶面高度

        // ---- 动臂塔座 / 油缸锚点 ----
        float towerFrontZ    = 4.45f;   // 塔座前缘 Z
        float towerSpacing   = 0.30f;   // 左右两个塔座支点中心的距离（可调）
        float towerWidth     = 0.10f;   // 单个塔座宽度(X)，夹在动臂根部之间
        float towerTopY      = 3.10f;
        float boomPinZ       = 5.00f;   // 动臂车架端铰点 Z
        float boomPinY       = 2.85f;   // 动臂车架端铰点 Y
        float boomBossR      = 0.30f;   // 塔顶铰点凸台半径
        float tiltAnchorZ    = 5.20f;   // 转斗油缸车架端锚点 Z
        float tiltAnchorY    = 3.45f;   // 转斗油缸车架端锚点 Y
        float liftAnchorX    = 0.52f;   // 举升油缸锚点 |X|
        float liftAnchorZ    = 5.30f;   // 举升油缸锚点 Z
        float liftAnchorY    = 1.88f;   // 举升油缸锚点 Y
        float pinRadius      = 0.08f;   // 动臂铰点销半径（= LoaderBoom 的 boomLength*0.05）

        osg::Vec4 bodyColor  = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f); // 车身亮黄
        osg::Vec4 darkColor  = osg::Vec4(0.10f, 0.11f, 0.13f, 1.0f); // 轮胎/底盘/配重黑灰
        osg::Vec4 glassColor = osg::Vec4(0.42f, 0.50f, 0.60f, 1.0f); // 玻璃蓝灰
        osg::Vec4 rimColor   = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f); // 轮毂黄
        osg::Vec4 pinColor   = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f); // 销轴银灰
        osg::Vec4 lightColor = osg::Vec4(0.88f, 0.89f, 0.90f, 1.0f); // 灯具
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

    /** 根据参数构建车身总成，返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};

#endif  // LOADER_BODY_H
