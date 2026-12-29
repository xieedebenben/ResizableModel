#ifndef OSGANDROIDDEMO_LOADERLINK_H
#define OSGANDROIDDEMO_LOADERLINK_H

#include <string>

#include <osg/Group>
#include <osg/Vec3>
#include <osg/Vec4>

/**
 * LoaderLink — 拉杆（连接摇臂下端与铲斗连杆耳销的连杆）。
 *
 * 局部坐标约定：
 *   X = 板厚方向（板以 x=0 居中，厚 linkT）
 *   Y = 杆长方向，原点为一端铰点，另一端在 Y = linkLength
 *   Z = 板宽方向（±pinRadius）
 */
class LoaderLink {
public:
    struct Params {
        // ---- 拉杆参数 ----
        float linkLength  = 0.30f;   // 两销中心距（拉杆长度）
        float linkT       = 0.03f;   // 拉杆板厚（X 方向）
        float pinRadius   = 0.03f;   // 两端销半径（同时是拉杆板半宽）

        // ---- 颜色 ----
        osg::Vec4 bodyColor   = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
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

    /** 根据参数构建拉杆（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::Group* build(const LoaderLink::Params& params);
};

#endif //OSGANDROIDDEMO_LOADERLINK_H
