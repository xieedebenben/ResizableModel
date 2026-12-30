#ifndef MACHINE_PART_UTILS_H
#define MACHINE_PART_UTILS_H

// ============================================================================
// MachinePartUtils.h — 工程机械共用简化几何工具
//
// 供 ExcavatorCrawlerBody / GraderBody / BulldozerBody 复用：履带行走机构、车轮、
// 驾驶室。坐标约定与 LoaderBody 一致（Y-up、X 左右、Z 前->后、前方为 -Z、
// 地面 Y=0，单位米）。所有几何只用 ModelBuilder 的 box/cylinder/quad 拼出，
// 不做液压、不做贴图、不做模型文件加载。
// ============================================================================

#include <osg/Vec4>

#include "ModelBuilder.h"

namespace MachinePartUtils {

/** 单条履带总成：履带体 + 前后驱动轮/导向轮 + 底部支重轮 + 顶部托链轮。 */
inline void addTrack(ModelBuilder& mesh, float x, float z, float trackLength,
                     float trackWidth, float trackHeight, float sprocketRadius,
                     const osg::Vec4& darkColor, const osg::Vec4& pinColor,
                     int sides = 16) {
    const float halfW = trackWidth * 0.5f;
    const float halfL = trackLength * 0.5f;
    const float r = sprocketRadius;

    // 履带体（简化为长条盒，包围驱动轮与导向轮）
    mesh.box(x, trackHeight * 0.5f, z, trackWidth, trackHeight,
             trackLength, darkColor);

    // 前后轮（略宽于履带，露出轮缘）
    const float endZ = halfL - r;
    for (int sz = -1; sz <= 1; sz += 2) {
        mesh.cylinderX(x - halfW - 0.02f, x + halfW + 0.02f,
                       r, z + sz * endZ, r, pinColor, sides);
    }
    // 底部支重轮、顶部托链轮（沿 X 的短圆柱，露出侧面）
    const float rollerR = r * 0.32f;
    const int rollerCount = 5;
    for (int i = 0; i < rollerCount; ++i) {
        const float rz = z - endZ + (2.0f * endZ) * i / (rollerCount - 1);
        mesh.cylinderX(x - halfW - 0.025f, x + halfW + 0.025f,
                       rollerR, rz, rollerR, pinColor, 10);
    }
    mesh.cylinderX(x - halfW - 0.02f, x + halfW + 0.02f,
                   trackHeight - rollerR, z, rollerR, pinColor, 10);
}

/** 单个车轮：轮胎圆柱 + 两侧轮毂。 */
inline void addWheel(ModelBuilder& mesh, float x, float y, float z,
                     float radius, float width, const osg::Vec4& darkColor,
                     const osg::Vec4& rimColor, int sides = 14) {
    const float halfW = width * 0.5f;
    mesh.cylinderX(x - halfW, x + halfW, y, z, radius, darkColor, sides);
    mesh.cylinderX(x - halfW - 0.015f, x - halfW + 0.01f,
                   y, z, radius * 0.52f, rimColor, sides);
    mesh.cylinderX(x + halfW - 0.01f, x + halfW + 0.015f,
                   y, z, radius * 0.52f, rimColor, sides);
}

/** 简化驾驶室：地板 + 顶棚 + 四角立柱 + 四面玻璃。 */
inline void addCab(ModelBuilder& mesh, float xCenter, float floorY,
                   float roofY, float frontZ, float rearZ, float width,
                   const osg::Vec4& bodyColor, const osg::Vec4& darkColor,
                   const osg::Vec4& glassColor) {
    const float xHalf = width * 0.5f;
    const float zMid = (frontZ + rearZ) * 0.5f;
    const float len = rearZ - frontZ;
    const float pillar = 0.10f;

    mesh.box(xCenter, floorY, zMid, width + 0.06f, 0.12f, len, bodyColor);
    mesh.box(xCenter, roofY, zMid, width + 0.14f, 0.14f, len + 0.14f, bodyColor);

    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            mesh.box(xCenter + sx * xHalf, (floorY + roofY) * 0.5f,
                     zMid + sz * len * 0.5f,
                     pillar, roofY - floorY, pillar, darkColor);
        }
    }

    const float gx = xHalf - 0.045f;
    const float gy0 = floorY + 0.16f;
    const float gy1 = roofY - 0.12f;
    const float gz0 = frontZ + 0.05f;
    const float gz1 = rearZ - 0.05f;
    mesh.quad(osg::Vec3(xCenter - gx, gy0, gz0), osg::Vec3(xCenter + gx, gy0, gz0),
              osg::Vec3(xCenter + gx, gy1, gz0), osg::Vec3(xCenter - gx, gy1, gz0),
              glassColor);
    mesh.quad(osg::Vec3(xCenter + gx, gy0, gz1), osg::Vec3(xCenter - gx, gy0, gz1),
              osg::Vec3(xCenter - gx, gy1, gz1), osg::Vec3(xCenter + gx, gy1, gz1),
              glassColor);
    mesh.quad(osg::Vec3(xCenter - gx, gy0, gz1), osg::Vec3(xCenter - gx, gy0, gz0),
              osg::Vec3(xCenter - gx, gy1, gz0), osg::Vec3(xCenter - gx, gy1, gz1),
              glassColor);
    mesh.quad(osg::Vec3(xCenter + gx, gy0, gz0), osg::Vec3(xCenter + gx, gy0, gz1),
              osg::Vec3(xCenter + gx, gy1, gz1), osg::Vec3(xCenter + gx, gy1, gz0),
              glassColor);
}

}  // namespace MachinePartUtils

#endif  // MACHINE_PART_UTILS_H
