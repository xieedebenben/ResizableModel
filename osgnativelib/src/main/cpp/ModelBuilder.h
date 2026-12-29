#ifndef MODEL_BUILDER_H
#define MODEL_BUILDER_H

// ============================================================================
// ModelBuilder.h — 过程式网格构造器（ModelBuilder）
//
// 用途：
//   LoaderBody / LoaderBucket / LoaderBoom / LoaderBell / LoaderLink /
//   GnssAntenna 等参数化模型共用的轻量几何构造工具，避免每个类各自复制一份
//   网格拼接代码。
//   所有几何都在 CPU 端用简单的三角形图元拼出来，只依赖 osg 核心库，
//   不依赖任何模型文件或 osgDB 插件。
//
// 坐标约定：
//   本类只对传入的坐标做几何运算，不强制某个场景轴向；各模型类在各自头文件里
//   声明自己的局部坐标系（例如整车/车身采用 OSG 默认的 Y-up：X 左右、Y 向上、
//   Z 前->后）。长度单位为米。
//
// 渲染方式：
//   不使用 OSG 的场景灯光（LightSource），而是每生成一个面就按面法线做一次
//   简单的"假光照"（见 shade()），把明暗直接烘焙进顶点颜色。因此：
//     - 每个三角面独立拥有一份顶点（不做索引复用、不做平滑法线），
//       相邻面之间是硬边（flat shading），棱角清晰；
//     - 顶点颜色、法线、顶点坐标三个数组长度始终一致，一一对应，
//       最终 geometry() 生成一个 GL_TRIANGLES 的非索引绘制集；
//     - 因为 shade() 里对 n·light 取了绝对值，面的绕序（正面/背面朝向）
//       不影响明暗结果，但调用方仍应保持绕序一致，方便以后接入剔除或光照。
//
// 基本用法：
//     ModelBuilder mesh;
//     mesh.box(0.0f, 1.0f, 2.0f, 1.0f, 0.5f, 0.8f, color);   // 拼几何
//     mesh.cylinderX(-0.3f, 0.3f, 1.0f, 2.0f, 0.05f, pinColor);
//     osg::Node* node = mesh.node();   // 得到可直接 addChild 的 Geode
//   （若想自己包 Geode，可用 mesh.geometry() 取 osg::Geometry。）
//
// 注意：
//   - 每次调用都会往内部三个 std::vector 里追加数据，构造完成后不要再往
//     同一个 ModelBuilder 里继续加几何（数组会在 geometry() 里被整体拷贝）。
//   - 所有图元输入的点必须是有限数值；退化面（三点共线、零长度圆柱/圆锥、
//     少于三个点的多边形等）会被跳过（quad/tri/cylinder/cone 均有保护），
//     调用方仍应尽量避免传入退化数据。
// ============================================================================

#include <algorithm>
#include <cmath>
#include <vector>

#include <osg/Array>     // osg::Vec3Array / osg::Vec4Array
#include <osg/Geode>     // node() 返回的叶子节点
#include <osg/Geometry>  // geometry() 返回的绘制对象
#include <osg/Group>     // 场景组织头文件（供包含本头文件的模块使用）
#include <osg/Math>      // osg::PIf 等数学常量
#include <osg/Vec2>      // plateX() 的 YZ 平面二维点
#include <osg/Vec3>      // 三维点 / 法线
#include <osg/Vec4>      // 顶点颜色 RGBA（各分量取 0~1，会乘上假光照系数）

class ModelBuilder {
public:
    // ------------------------------------------------------------------------
    // 几何工具函数
    // ------------------------------------------------------------------------

    /**
     * Newell 方法求空间多边形的平均法线。
     *
     * 相比任取三个相邻点做叉积，Newell 方法对所有顶点累加得到的是整个
     * 多边形的"面积加权法线"：
     *   - 对凹多边形、顶点几乎共线、相邻三点接近共线（叉积数值不稳定）的
     *     情况都更稳定；
     *   - 对顶点顺/逆时针绕序不敏感，只是结果方向会随绕序翻转（取绝对值
     *     之后的明暗不受影响）。
     *
     * @param pts 空间多边形顶点（按顺序首尾相连，不要求重复首点）。
     * @return 单位法线；如果多边形退化（面积为 0）则返回 (0, 1, 0) 兜底。
     */
    static osg::Vec3 planeNormal(const std::vector<osg::Vec3>& pts) {
        osg::Vec3 n(0.0f, 0.0f, 0.0f);
        const size_t count = pts.size();
        for (size_t i = 0; i < count; ++i) {
            const osg::Vec3& a = pts[i];
            const osg::Vec3& b = pts[(i + 1) % count];
            // Newell 公式：n += (a - b) 与 (a + b) 的分量交叉项
            n.x() += (a.y() - b.y()) * (a.z() + b.z());
            n.y() += (a.z() - b.z()) * (a.x() + b.x());
            n.z() += (a.x() - b.x()) * (a.y() + b.y());
        }
        if (n.length() < 1e-12f) return osg::Vec3(0.0f, 1.0f, 0.0f);
        n.normalize();
        return n;
    }

    // ------------------------------------------------------------------------
    // 基础面片
    // ------------------------------------------------------------------------

    /**
     * 四边面片（a-b-c-d 依次相连），拆成 (a,b,c) 与 (a,c,d) 两个三角形。
     *
     * 要求：四点共面或近似共面；法线取 (b-a)×(c-a)。
     * 适用于平面、板面、盒子的各个面等。
     * 若三点共线/重合导致叉积为零（退化面），直接跳过该面，避免产生 NaN 法线。
     *
     * @param a,b,c,d 四个顶点，按多边形边界顺序给出。
     * @param color   面颜色（RGBA，内部会乘上假光照系数后写入顶点颜色）。
     */
    void quad(const osg::Vec3& a, const osg::Vec3& b,
              const osg::Vec3& c, const osg::Vec3& d,
              const osg::Vec4& color) {
        osg::Vec3 n = (b - a) ^ (c - a);
        if (n.length2() < 1e-16f) return;   // 退化面：法线为零，跳过
        n.normalize();
        const osg::Vec4 s = shade(color, n);
        push(a, n, s); push(b, n, s); push(c, n, s);
        push(a, n, s); push(c, n, s); push(d, n, s);
    }

    /**
     * 三角面片。
     *
     * @param a,b,c 三个顶点；法线取 (b-a)×(c-a)。
     * @param color 面颜色。
     * 退化三角形（三点共线/重合）直接跳过。
     */
    void tri(const osg::Vec3& a, const osg::Vec3& b,
             const osg::Vec3& c, const osg::Vec4& color) {
        osg::Vec3 n = (b - a) ^ (c - a);
        if (n.length2() < 1e-16f) return;   // 退化面：法线为零，跳过
        n.normalize();
        const osg::Vec4 s = shade(color, n);
        push(a, n, s); push(b, n, s); push(c, n, s);
    }

    // ------------------------------------------------------------------------
    // 基本体
    // ------------------------------------------------------------------------

    /**
     * 轴对齐长方体：中心点 + 半尺寸。
     *
     * 六个面分别调用 quad() 生成，每个面的明暗由各自法线决定。
     *
     * @param center 立方体中心坐标。
     * @param half   三个方向上的半长（x/y/z 的半宽、半高、半深）。
     * @param color  面颜色。
     */
    void box(const osg::Vec3& center, const osg::Vec3& half,
             const osg::Vec4& color) {
        const float x0 = center.x() - half.x(), x1 = center.x() + half.x();
        const float y0 = center.y() - half.y(), y1 = center.y() + half.y();
        const float z0 = center.z() - half.z(), z1 = center.z() + half.z();
        osg::Vec3 a(x0, y0, z0), b(x1, y0, z0), c(x1, y1, z0), d(x0, y1, z0);
        osg::Vec3 e(x0, y0, z1), f(x1, y0, z1), g(x1, y1, z1), h(x0, y1, z1);
        quad(a, b, c, d, color); // -Z 面
        quad(e, f, g, h, color); // +Z 面
        quad(a, e, h, d, color); // -X 面
        quad(b, c, g, f, color); // +X 面
        quad(a, b, f, e, color); // -Y 面
        quad(d, h, g, c, color); // +Y 面
    }

    /**
     * 轴对齐长方体：中心点 + 全尺寸（长宽高）。
     *
     * 便于按"位置 + 尺寸"书写模型（如车架、驾驶室、配重块等），
     * 内部直接转成 box(center, half) 调用。
     *
     * @param cx,cy,cz 中心点坐标。
     * @param sx,sy,sz 沿 X/Y/Z 的全长（不是半径）。
     * @param color    面颜色。
     */
    void box(float cx, float cy, float cz, float sx, float sy, float sz,
             const osg::Vec4& color) {
        box(osg::Vec3(cx, cy, cz), osg::Vec3(sx * 0.5f, sy * 0.5f, sz * 0.5f),
            color);
    }

    /**
     * 任意方向的圆柱（含两端圆盖），用 sides 个侧面四边形近似。
     *
     * 实现要点：
     *   - 以 a->b 为轴，构造与轴垂直的两个正交基 u、v；
     *     参考向量默认取 +Z，若轴与 +Z 几乎平行（|axis·ref| > 0.95）
     *     改用 +X，避免叉积退化；
     *   - 每一段圆周生成一个侧面 quad，并在 a、b 两端各补一个三角形
     *     组成端盖扇形；
     *   - 侧面法线沿半径方向，所以沿轴方向的非均匀缩放不会破坏明暗。
     *
     * 典型用途：销轴、油缸缸筒/活塞杆、轮胎、轮毂、铰接销等。
     *
     * @param a,b    圆柱轴线两端点（a 到 b 为轴向，长度 = |b-a|）。
     * @param radius 半径。
     * @param color  颜色。
     * @param sides  圆周细分段数（默认 12；越大约圆滑）。
     */
    void cylinder(const osg::Vec3& a, const osg::Vec3& b, float radius,
                  const osg::Vec4& color, int sides = 12) {
        osg::Vec3 axis = b - a;
        const float len = axis.length();
        if (len < 1e-5f) return;          // 零长度轴直接忽略，避免除零
        axis /= len;
        osg::Vec3 u, v;
        axisBasis(axis, u, v);            // 构造与轴垂直的正交基 u、v
        for (int i = 0; i < sides; ++i) {
            const float t0 = 2.0f * osg::PIf * i / sides;
            const float t1 = 2.0f * osg::PIf * (i + 1) / sides;
            const osg::Vec3 r0 = u * (std::cos(t0) * radius) + v * (std::sin(t0) * radius);
            const osg::Vec3 r1 = u * (std::cos(t1) * radius) + v * (std::sin(t1) * radius);
            quad(a + r0, a + r1, b + r1, b + r0, color); // 侧面
            tri(a, a + r1, a + r0, color);               // a 端盖扇形
            tri(b, b + r0, b + r1, color);               // b 端盖扇形
        }
    }

    /**
     * 沿 X 轴的圆柱：cylinder() 的便捷封装。
     *
     * 装载机上大量销轴、横管、铰接轴都平行于 X 轴，只需给 x 范围与
     * (y,z) 圆心位置即可（如摇臂销、铲斗主销、车架铰点销）。
     *
     * @param x0,x1  圆柱在 X 轴上的两个端点。
     * @param y,z    圆心在 YZ 平面上的坐标。
     * @param radius 半径。
     * @param color  颜色。
     * @param sides  圆周细分段数。
     */
    void cylinderX(float x0, float x1, float y, float z, float radius,
                   const osg::Vec4& color, int sides = 12) {
        cylinder(osg::Vec3(x0, y, z), osg::Vec3(x1, y, z), radius, color, sides);
    }

    /**
     * 沿 Y 轴的圆柱：cylinder() 的便捷封装，轴线平行于 Y 轴（竖直方向）。
     *
     * 只需给出圆柱在 Y 轴上的两个端点 y0/y1，以及圆心在 XZ 平面上的位置
     * (x, z)。用于竖直销轴、立柱、圆管等（如中央铰接销、竖直支撑等）。
     *
     * @param y0,y1  圆柱在 Y 轴上的两个端点（轴线从 (x,y0,z) 到 (x,y1,z)）。
     * @param x,z    圆心在 XZ 平面上的坐标。
     * @param radius 半径。
     * @param color  颜色。
     * @param sides  圆周细分段数。
     */
    void cylinderY(float x, float y0, float y1, float z, float radius,
                   const osg::Vec4& color, int sides = 12) {
        cylinder(osg::Vec3(x, y0, z), osg::Vec3(x, y1, z), radius, color, sides);
    }

    /**
     * 沿 Z 轴的圆柱：cylinder() 的便捷封装，轴线平行于 Z 轴（前后方向）。
     *
     * 只需给出圆柱在 Z 轴上的两个端点 z0/z1，以及圆心在 XY 平面上的位置
     * (x, y)。用于前后方向的销轴、圆管、销孔凸台等。
     *
     * @param z0,z1  圆柱在 Z 轴上的两个端点（轴线从 (x,y,z0) 到 (x,y,z1)）。
     * @param x,y    圆心在 XY 平面上的坐标。
     * @param radius 半径。
     * @param color  颜色。
     * @param sides  圆周细分段数。
     */
    void cylinderZ(float x, float y, float z0, float z1, float radius,
                   const osg::Vec4& color, int sides = 12) {
        cylinder(osg::Vec3(x, y, z0), osg::Vec3(x, y, z1), radius, color, sides);
    }

    /**
     * 任意方向的圆锥/圆台（截头圆锥），用 sides 个侧面三角形/四边形近似。
     *
     * 实现要点与 cylinder() 一致：
     *   - 以 a->b 为轴构造与轴垂直的正交基 u、v（轴与 +Z 几乎平行时
     *     参考向量改用 +X，避免叉积退化）；
     *   - a 端为底面，半径 radiusBase；b 端为顶面，半径 radiusTip：
     *       * radiusTip <= 0 时退化为尖顶圆锥：每个圆周分段生成一个以 b
     *         为顶点的侧面三角形，b 端不再封口；
     *       * radiusTip > 0 时为圆台：每个分段生成一个侧面四边形，并在
     *         b 端补三角形组成端盖扇形；
     *   - a 端始终用三角形扇形封底；侧面为平面着色（每面独立法线）。
     *
     * 典型用途：斗齿、锥形销、锥形灯罩、变径过渡段等。
     *
     * @param a,b        圆锥轴线两端点：a 为底面圆心，b 为顶点（或圆台顶面圆心）。
     * @param radiusBase 底面（a 端）半径，应 > 0。
     * @param radiusTip  顶面（b 端）半径；传 0（或负值）表示尖顶圆锥。
     * @param color      颜色。
     * @param sides      圆周细分段数（默认 12）。
     */
    void cone(const osg::Vec3& a, const osg::Vec3& b,
              float radiusBase, float radiusTip,
              const osg::Vec4& color, int sides = 12) {
        osg::Vec3 axis = b - a;
        const float len = axis.length();
        if (len < 1e-5f || radiusBase <= 0.0f) return;
        axis /= len;
        osg::Vec3 u, v;
        axisBasis(axis, u, v);            // 构造与轴垂直的正交基 u、v
        const bool hasTip = radiusTip > 1e-5f;
        for (int i = 0; i < sides; ++i) {
            const float t0 = 2.0f * osg::PIf * i / sides;
            const float t1 = 2.0f * osg::PIf * (i + 1) / sides;
            const osg::Vec3 dir0 = u * std::cos(t0) + v * std::sin(t0);
            const osg::Vec3 dir1 = u * std::cos(t1) + v * std::sin(t1);
            const osg::Vec3 a0 = a + dir0 * radiusBase;
            const osg::Vec3 a1 = a + dir1 * radiusBase;
            if (hasTip) {
                const osg::Vec3 b0 = b + dir0 * radiusTip;
                const osg::Vec3 b1 = b + dir1 * radiusTip;
                quad(a0, a1, b1, b0, color);   // 圆台侧面
                tri(b, b0, b1, color);         // b 端盖扇形
            } else {
                tri(a0, a1, b, color);         // 圆锥侧面三角形汇聚到顶点 b
            }
            tri(a, a1, a0, color);             // a 端盖扇形
        }
    }

    /**
     * 尖顶圆锥：cone() 的简化重载，底面圆心 a、半径 radius，顶点 b。
     *
     * 等价于 cone(a, b, radius, 0.0f, color, sides)：只封闭 a 端底面，
     * b 端汇聚成尖点。参数顺序与 cylinder() 保持一致。
     *
     * @param a,b    轴线两端点（a 为底面圆心，b 为圆锥顶点）。
     * @param radius 底面半径。
     * @param color  颜色。
     * @param sides  圆周细分段数（默认 12）。
     */
    void cone(const osg::Vec3& a, const osg::Vec3& b, float radius,
              const osg::Vec4& color, int sides = 12) {
        cone(a, b, radius, 0.0f, color, sides);
    }

    // ------------------------------------------------------------------------
    // 变截面/异形构件
    // ------------------------------------------------------------------------

    /**
     * 沿 YZ 平面内折线扫掠矩形截面的箱形梁（支持沿长度渐变截面尺寸）。
     *
     * 截面定义：
     *   - 宽度 w 沿 X 轴方向（左右对称于路径点的 x 坐标）；
     *   - 高度 h 沿"在 YZ 平面内垂直于路径切线"的方向 n：
     *       n = (0, tangent.z, -tangent.y) 归一化；
     *     即当梁沿 -Z 方向前进时，h 方向朝上/下（±Y）；
     *   - 因此路径必须近似位于某个 YZ 平面内（路径点的 x 只作为梁中心线
     *     的 X 偏移，不参与切线/法线计算）。动臂、挡泥板、侧板边框、
     *     铲斗耳板的边条都是用这个函数扫出来的。
     *
     * 渐变规则：
     *   - 按折线累计弧长归一化 t∈[0,1]，w = lerp(w0,w1,t)，h = lerp(h0,h1,t)；
     *   - 相邻两站截面之间用 4 个 quad 连成侧面；
     *   - capStart/capEnd 控制首尾两端面是否封口（封口用 quad）。
     *
     * 注意：
     *   - 折线拐角处直接用该点的切线方向生成截面，没有做斜接（miter）
     *     修正，拐角很急时外侧会有轻微"收缩"，做平滑曲线时多采样几段即可；
     *   - 首尾的切线用相邻单段差向量近似。
     *
     * @param path     路径点序列（至少 2 个点），点坐标为 (x, y, z)。
     * @param w0,w1    起点/终点的截面宽度（沿 X）。
     * @param h0,h1    起点/终点的截面高度（沿 YZ 平面法向）。
     * @param color    颜色。
     * @param capStart 是否封闭起点端面。
     * @param capEnd   是否封闭终点端面。
     */
    void beam(const std::vector<osg::Vec3>& path, float w0, float w1,
              float h0, float h1, const osg::Vec4& color,
              bool capStart = true, bool capEnd = true) {
        if (path.size() < 2) return;
        // 按弧长归一化，便于做线性渐变（保证不同长度的段上渐变速率一致）
        std::vector<float> s(path.size(), 0.0f);
        for (size_t i = 1; i < path.size(); ++i) {
            s[i] = s[i - 1] + (path[i] - path[i - 1]).length();
        }
        const float total = std::max(s.back(), 1e-5f);
        const osg::Vec3 xAxis(1.0f, 0.0f, 0.0f);

        // 在路径第 i 个点处生成一个矩形截面的四个角点（顺序：-X下、+X下、
        // +X上、-X上，保证相邻截面之间能按同样顺序配成四个侧面）
        auto makeRing = [&](size_t i) {
            const osg::Vec3 tangent =
                (path[std::min(i + 1, path.size() - 1)] -
                 path[i == 0 ? 0 : i - 1]);     // 首尾用单侧差分近似切线
            osg::Vec3 n(0.0f, tangent.z(), -tangent.y());
            if (n.length() < 1e-5f) n.set(0.0f, 1.0f, 0.0f);
            n.normalize();
            const float t = s[i] / total;
            const float w = w0 + (w1 - w0) * t;
            const float h = h0 + (h1 - h0) * t;
            std::vector<osg::Vec3> r(4);
            r[0] = path[i] - xAxis * (w * 0.5f) - n * (h * 0.5f);
            r[1] = path[i] + xAxis * (w * 0.5f) - n * (h * 0.5f);
            r[2] = path[i] + xAxis * (w * 0.5f) + n * (h * 0.5f);
            r[3] = path[i] - xAxis * (w * 0.5f) + n * (h * 0.5f);
            return r;
        };

        std::vector<osg::Vec3> ringA = makeRing(0);
        const std::vector<osg::Vec3> ringStart = ringA;
        for (size_t i = 1; i < path.size(); ++i) {
            std::vector<osg::Vec3> ringB = makeRing(i);
            for (int k = 0; k < 4; ++k) {
                const int k2 = (k + 1) % 4;
                quad(ringA[k], ringA[k2], ringB[k2], ringB[k], color);
            }
            ringA = ringB;
        }
        // 首尾端面封口
        if (capStart) quad(ringStart[0], ringStart[1], ringStart[2], ringStart[3], color);
        if (capEnd)   quad(ringA[0], ringA[1], ringA[2], ringA[3], color);
    }

    /**
     * 将任意空间平面多边形沿其法线挤出成有厚度的板件。
     *
     * 与 plateX() 的区别：plate() 接受的是空间中的 3D 点，挤出方向由
     * 点绕序经 Newell 方法自动求得（沿法线反方向偏移 thickness），
     * 适合不平行于 X 轴、或法线方向任意的平面板件（如斜置的支架板、
     * 倾斜耳板等）。
     *
     * 三角化方式：两端面都以多边形质心为中心做扇形三角化，因此多边形
     * 需要是凸多边形或关于质心的星形多边形；侧面由相邻两个顶点在前后
     * 两层之间连成四边形。
     *
     * @param points    同一平面内的多边形顶点（按边界顺序排列，≥3 个点）。
     * @param thickness 板厚（沿法线反方向的偏移量，应 > 0）。
     * @param color     颜色。
     */
    void plate(const std::vector<osg::Vec3>& points, float thickness,
               const osg::Vec4& color) {
        if (points.size() < 3) return;
        // 点绕序决定的法线，以及挤出方向（法线反方向）
        const osg::Vec3 normal = planeNormal(points);
        const osg::Vec3 offset = normal * (-thickness);

        // 求质心，用作两端面扇形三角化的中心点
        osg::Vec3 center(0.0f, 0.0f, 0.0f);
        for (const auto& p : points) center += p;
        center /= static_cast<float>(points.size());

        const size_t count = points.size();
        for (size_t i = 0; i < count; ++i) {
            const osg::Vec3& p = points[i];
            const osg::Vec3& q = points[(i + 1) % count];
            const osg::Vec3 p2 = p + offset;
            const osg::Vec3 q2 = q + offset;
            // 侧面（p -> q -> q2 -> p2）
            quad(p, q, q2, p2, color);
            // 起始面（法线朝 normal 方向一侧）与背面，均采用质心扇形
            tri(center, q, p, color);
            tri(center + offset, p2, q2, color);
        }
    }
    /**
     * 四边形板件：4 点版 plate() 重载，语义等同于 plate({a,b,c,d}, thickness, color)。
     *
     * 适用于直接由四个角点描述的平面板（如铲斗的顶盖、底板、后壁、侧壁板面等），
     * 省去调用方手动建 std::vector<osg::Vec3>。
     *
     * 约定：
     *   - a-b-c-d 必须是按边界顺序排列的同一平面内四边形的四个顶点
     *     （顺/逆时针均可，a 与 c、b 与 d 为对角点）；
     *   - 挤出方向由顶点绕序经 Newell 法线自动决定（沿法线反方向偏移 thickness），
     *     想改变厚度朝向就交换/倒转顶点顺序；
     *   - 四边形需为凸四边形（端面按质心扇形三角化）。
     *
     * @param a,b,c,d   四边形四个顶点（按边界顺序）。
     * @param thickness 板厚（> 0）。
     * @param color     颜色。
     */
    void plate(const osg::Vec3& a, const osg::Vec3& b,
               const osg::Vec3& c, const osg::Vec3& d,
               float thickness, const osg::Vec4& color) {
        std::vector<osg::Vec3> points;
        points.reserve(4);
        points.push_back(a);
        points.push_back(b);
        points.push_back(c);
        points.push_back(d);
        plate(points, thickness, color);
    }

    /**
     * 居中挤出的板件：以 points 所在平面为中面，沿法线正反两个方向各偏移
     * thickness/2，板件关于输入平面完全对称。
     *
     * 与 plate() 的区别：plate() 把输入点当作板的一个表面、只往法线反方向
     * 挤出，结果依赖顶点绕序；当调用方希望"输入平面 = 板中面"、不想关心
     * 绕序导致的偏移方向时用本函数（例如按对称中心布置的连杆、耳板）。
     *
     * @param points    同一平面内的多边形顶点（边界顺序，≥3 个点）。
     * @param thickness 板厚（以输入平面为中面向两侧各挤 thickness/2）。
     * @param color     颜色。
     */
    void plateCentered(const std::vector<osg::Vec3>& points, float thickness,
                       const osg::Vec4& color) {
        if (points.size() < 3) return;
        const osg::Vec3 normal = planeNormal(points);
        const float half = thickness * 0.5f;
        // plate() 总是沿法线反方向(-normal)挤出整个厚度，
        // 因此先把顶点沿 +normal 平移半个板厚，挤出后板恰好跨 [-half, +half]
        std::vector<osg::Vec3> shifted;
        shifted.reserve(points.size());
        for (const auto& p : points) shifted.push_back(p + normal * half);
        plate(shifted, thickness, color);
    }

    /** 四边形居中挤出板件：语义等同于 plateCentered({a,b,c,d}, thickness, color)。 */
    void plateCentered(const osg::Vec3& a, const osg::Vec3& b,
                       const osg::Vec3& c, const osg::Vec3& d,
                       float thickness, const osg::Vec4& color) {
        std::vector<osg::Vec3> points;
        points.reserve(4);
        points.push_back(a);
        points.push_back(b);
        points.push_back(c);
        points.push_back(d);
        plateCentered(points, thickness, color);
    }

    /**
     * 将 YZ 平面内的多边形 (y,z) 沿 X 从 x0 挤出到 x1，生成板件。
     *
     * 用于大臂叉耳板、摇臂、拉杆、铲斗耳板、支架等"侧视轮廓已知、
     * 厚度沿 X 方向"的零件。多边形顶点用 osg::Vec2 表示 (y, z)。
     *
     * 三角化方式：在 x0、x1 两个端面上以多边形质心做扇形三角化，
     * 适合凸多边形及关于质心的星形多边形；侧面由相邻顶点在 x0/x1
     * 两层之间连成四边形。
     *
     * 注意：x0、x1 顺序任意（内部不强制大小关系，面朝向由绕序决定，
     * 明暗用绝对值所以不影响观感）。
     *
     * @param polyYZ 多边形顶点 (y, z)，按边界顺序排列，至少 3 个点。
     * @param x0,x1  板件在 X 方向的两个端面位置（板厚 = |x1 - x0|）。
     * @param color  颜色。
     */
    void plateX(const std::vector<osg::Vec2>& polyYZ, float x0, float x1,
                const osg::Vec4& color) {
        if (polyYZ.size() < 3) return;
        osg::Vec2 c(0.0f, 0.0f);
        for (const auto& p : polyYZ) c += p;
        c /= static_cast<float>(polyYZ.size());

        for (size_t i = 0; i < polyYZ.size(); ++i) {
            const osg::Vec2& p = polyYZ[i];
            const osg::Vec2& q = polyYZ[(i + 1) % polyYZ.size()];
            // 侧面
            quad(osg::Vec3(x0, p.x(), p.y()), osg::Vec3(x0, q.x(), q.y()),
                 osg::Vec3(x1, q.x(), q.y()), osg::Vec3(x1, p.x(), p.y()), color);
            // 两端面（质心扇形）
            tri(osg::Vec3(x0, c.x(), c.y()), osg::Vec3(x0, q.x(), q.y()),
                osg::Vec3(x0, p.x(), p.y()), color);
            tri(osg::Vec3(x1, c.x(), c.y()), osg::Vec3(x1, p.x(), p.y()),
                osg::Vec3(x1, q.x(), q.y()), color);
        }
    }

    /**
     * 以 (y,z) 为圆心、沿 X 生成圆盘/短圆柱，等价于 cylinderX()。
     *
     * 语义化命名：用于铲斗耳板销孔处的圆形凸台、摇臂轴头等"圆盘状"
     * 零件时更直观；参数含义与 cylinderX 完全一致。
     *
     * @param x0,x1  圆柱在 X 方向的两个端面位置。
     * @param y,z    圆心 (y, z)。
     * @param radius 半径。
     * @param color  颜色。
     * @param sides  圆周细分段数（默认 14）。
     */
    void discX(float x0, float x1, float y, float z, float radius,
               const osg::Vec4& color, int sides = 14) {
        cylinderX(x0, x1, y, z, radius, color, sides);
    }

    // ------------------------------------------------------------------------
    // 输出为 OSG 节点
    // ------------------------------------------------------------------------

    /**
     * 把累积的顶点/法线/颜色生成一个 osg::Geometry。
     *
     * 生成内容：
     *   - 顶点数组：Vec3Array（拷贝自内部 _v）；
     *   - 颜色数组：Vec4Array，BIND_PER_VERTEX（与每个顶点一一对应）；
     *   - 法线数组：Vec3Array，BIND_PER_VERTEX；
     *   - 一个 DrawArrays 图元集：GL_TRIANGLES，从 0 画到顶点总数。
     * 因为所有图元都已展开为非索引三角形，顶点数即三角形数 × 3。
     *
     * 返回的 Geometry 由调用方管理生命周期（new 出来的 ref_ptr 接管）。
     */
    osg::ref_ptr<osg::Geometry> geometry() const {
        osg::ref_ptr<osg::Geometry> geom = new osg::Geometry;
        geom->setVertexArray(new osg::Vec3Array(_v.begin(), _v.end()));
        geom->setColorArray(new osg::Vec4Array(_c.begin(), _c.end()),
                            osg::Array::BIND_PER_VERTEX);
        geom->setNormalArray(new osg::Vec3Array(_n.begin(), _n.end()),
                             osg::Array::BIND_PER_VERTEX);
        geom->addPrimitiveSet(new osg::DrawArrays(
            GL_TRIANGLES, 0, static_cast<GLsizei>(_v.size())));
        return geom.release();
    }

    /**
     * 把 geometry() 包进一个 osg::Geode 返回（最常用的输出方式）。
     *
     * 例：root->addChild(mesh.node());
     * 返回的 Geode 由调用方持有引用。
     */
    osg::ref_ptr<osg::Node> node() const {
        osg::ref_ptr<osg::Geode> geode = new osg::Geode;
        geode->addDrawable(geometry());
        return geode.release();
    }

private:
    /**
     * 由单位轴向 axis 构造一组与它垂直的正交基 (u, v)（右手系近似，u、v 单位长）。
     * cylinder()/cone() 共用：参考向量默认取 +Z，轴与 +Z 几乎平行
     * （|axis·ref| > 0.95）时改用 +X，避免叉积退化为零。
     */
    static void axisBasis(const osg::Vec3& axis, osg::Vec3& u, osg::Vec3& v) {
        osg::Vec3 ref(0.0f, 0.0f, 1.0f);
        if (std::fabs(axis * ref) > 0.95f) ref.set(1.0f, 0.0f, 0.0f);
        u = axis ^ ref; u.normalize();
        v = axis ^ u; v.normalize();
    }

    /**
     * 假光照：按照面法线 n 把基础颜色 c 压暗/提亮。
     *
     * 固定方向光向量 light = (0.35, 0.85, 0.40)（约为单位向量，来自
     * 前上方偏侧面），lit = 0.62 + 0.38 * |n·light| 落在 [0.62, 1.0]：
     *   - 即使背光面也有 0.62 的保底亮度，不会出现纯黑面；
     *   - 取绝对值使正反两面明暗相同（配合双面渲染，不依赖面绕序）；
     *   - 结果直接乘到 RGB 上，alpha 保持不变。
     * 由于这是逐面计算的常量色，同一面的 3 或 6 个顶点共享同一个结果，
     * 最终得到平面着色（flat shading）的视觉效果。
     */
    static osg::Vec4 shade(const osg::Vec4& c, const osg::Vec3& n) {
        const osg::Vec3 light(0.35f, 0.85f, 0.40f);
        const float lit = 0.62f + 0.38f * std::abs(n * light);
        return osg::Vec4(c.r() * lit, c.g() * lit, c.b() * lit, c.a());
    }

    /** 向三个并行数组追加一个顶点（位置 / 法线 / 着色后的颜色）。 */
    void push(const osg::Vec3& v, const osg::Vec3& n, const osg::Vec4& c) {
        _v.push_back(v); _n.push_back(n); _c.push_back(c);
    }

    std::vector<osg::Vec3> _v;  // 顶点坐标（三角形列表，每 3 个一组）
    std::vector<osg::Vec3> _n;  // 每个顶点对应的面法线
    std::vector<osg::Vec4> _c;  // 每个顶点对应已烘焙明暗的颜色
};

#endif  // MODEL_BUILDER_H
