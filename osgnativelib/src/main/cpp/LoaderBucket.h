#ifndef LOADER_BUCKET_H
#define LOADER_BUCKET_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

/**
 * LoaderBucket — 参数化装载机铲斗（黄色整体斗体 + 斗齿 + 背板耳板）。
 *
 * 局部坐标约定（注意：与车身 LoaderBody 的 Y-up/Z-后 不同，本类以主销为原点）：
 *   X = 斗宽方向（左右对称，±width/2）
 *   Y = 斗深方向：主销在 Y=0，向铲尖方向为 +Y（铲尖在 Y=depthMainPin）
 *   Z = 斗高方向：底板在 -Z 侧，顶盖/斗口在 +Z 侧，主销高度为 Z=0
 *
 * 关键点（均由参数通过极坐标给出）：
 *   - 主销 mainPin：原点 (Y=0, Z=0)，位于 X=±widthMainPin/2 的两块耳板上；
 *   - 连杆耳销 linkPin：从铲尖出发，沿与"铲尖->主销"成 angleDegLinkPin 的方向，
 *     距离 depthLinkPin；
 *   - 铲尖 toothTip：(Y=depthMainPin, Z=0)；
 *   - K 点（底板后角）、顶盖前缘 top 等见 build() 内注释。
 *
 * 斗背外侧带左右两块耳板（X=±widthMainPin/2 处，厚 thickness），同时承载
 * 主销（与动臂铰接，铲斗绕其转动）和连杆耳销（与拉杆铰接）。
 * 只依赖 osg 核心库，不依赖任何模型插件；所有几何由尺寸参数过程式生成。
 */
class LoaderBucket {
public:
    struct Params {
        float width           = 2.0f;    // 斗宽 W（X 方向）
        float depthBottom     = 1.15f;   // 铲尖到 K 点(底板后角)的距离，沿底板方向
        float depthMainPin    = 1.55f;   // 铲尖到主销的距离
        float depthLinkPin    = 1.65f;   // 铲尖到连杆耳销的距离
        float depthTop        = 1.45f;   // 铲尖到斗口前缘(顶盖前缘 top)的距离
        float angleDegMainPin = 10.0f;   // 铲尖->主销方向与铲尖->K点(底板)方向的夹角
        float angleDegLinkPin = 15.0f;   // 铲尖->主销方向与铲尖->连杆耳销方向的夹角
        float angleDegTop     = 40.0f;   // 铲尖->主销方向与铲尖->斗口前缘方向的夹角
        float widthMainPin    = 0.8f;    // 左右两块耳板的中心距（主销长度）
        float widthLinkPin    = 0.8f;    // 连杆耳销长度（与耳板间距一致）
        float thickness       = 0.02f;   // 板厚 t（斗体板与耳板通用）

        int   toothCount      = 6;       // 斗齿数 n
        float toothLength     = 0.10f;   // 斗齿前伸长度
        float toothWidth      = 0.10f;   // 单齿宽度
        float toothHeight     = 0.04f;   // 单齿根部高度

        osg::Vec4 bodyColor   = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f); // 斗体亮黄
        osg::Vec4 edgeColor   = osg::Vec4(0.59f, 0.58f, 0.59f, 1.0f); // 切削刃/斗齿黄
        osg::Vec4 pinColor    = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f); // 销轴银灰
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

    /** 根据参数构建完整铲斗（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const LoaderBucket::Params& params);
};

#endif  // LOADER_BUCKET_H
