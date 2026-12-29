//
// Created by 10414 on 2026/12/25.
//

#ifndef OSGANDROIDDEMO_GEOMETRYUTILS_H
#define OSGANDROIDDEMO_GEOMETRYUTILS_H

#include <osg/Vec3>

class GeometryUtils {
public:
    static osg::Vec3 extendLine(const osg::Vec3& p1, const osg::Vec3& p2, float exLength)
    {
        osg::Vec3 dir = p2 - p1;
        float len = dir.length();
        if (len < 1e-12) return p2;  // 两点重合，直接返回
        dir.normalize();
        return p2 + dir * exLength;
    }
};


#endif //OSGANDROIDDEMO_GEOMETRYUTILS_H
