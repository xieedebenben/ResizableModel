#ifndef OSGANDROIDDEMO_LOADERBELL_H
#define OSGANDROIDDEMO_LOADERBELL_H

#include <string>

#include <osg/Group>
#include <osg/Vec3>
#include <osg/Vec4>

/**
 * LoaderBell — 摇臂（Z 型反转连杆的中间摆臂）。
 *
 * 局部坐标约定：
 *   X = 板厚方向（板以 x=0 居中，厚 bellT）
 *   Y = 臂长方向，原点为摇臂中心铰点（装配时与 LoaderBoom 的 bellPivot 重合）
 *   Z = 板宽方向（±pinRadius）
 *
 * 上端 (Y = +bellTop) 与转斗油缸活塞杆铰接，下端 (Y = -bellBottom) 与拉杆铰接。
 * 摇臂中心铰点的销轴由 LoaderBoom 绘制，本类只绘制摇臂板与上、下两端的销。
 */
class LoaderBell {
public:
    struct Params {
        // ---- 摇臂参数 ----
        float bellTop     = 0.60f;   // 上臂长：中心铰点 -> 转斗油缸活塞杆销
        float bellBottom  = 0.60f;   // 下臂长：中心铰点 -> 拉杆销
        float bellT       = 0.10f;   // 摇臂板厚（X 方向）
        float pinRadius   = 0.06f;   // 上下端销半径（同时是摇臂板的半宽）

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

    /** 根据参数构建摇臂（上述局部坐标系），返回可直接加入场景的 Group。 */
    static osg::ref_ptr<osg::Group> build(const LoaderBell::Params& params);
};

#endif //OSGANDROIDDEMO_LOADERBELL_H
