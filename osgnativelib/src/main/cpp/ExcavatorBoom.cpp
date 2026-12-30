#include "ExcavatorBoom.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool ExcavatorBoom::checkParams(const Params& p, std::string* reason) {
//    auto fail = [reason](const char* msg) {
//        if (reason) *reason = msg;
//        return false;
//    };
//    if (p.tipReachZ <= 0.0f || p.tipRiseY <= 0.0f)
//        return fail("tipReachZ / tipRiseY must be > 0");
//    if (p.archHeight < 0.0f) return fail("archHeight must not be negative");
//    if (p.width <= 0.0f || p.plateThickness <= 0.0f || p.sidePlateHeight <= 0.0f)
//        return fail("width / plateThickness / sidePlateHeight must be > 0");
//    if (2.0f * p.plateThickness >= p.width)
//        return fail("plateThickness too large: side plates overlap");
//    if (p.pinRadius <= 0.0f || p.crossTubeRadius <= 0.0f)
//        return fail("pinRadius / crossTubeRadius must be > 0");
    return true;
}

osg::Group* ExcavatorBoom::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "ExcavatorBoom", "invalid params: %s", why.c_str());
    }

    float pinRadius = p.length * 0.05f; // 轴销半径
    float rootPinT = p.length * 0.14f;  // 大臂根部销长度
    float tipPintT = p.length * 0.1f; // 大臂前端销长度

    float length1 = p.length1;
    float length2 = p.length2;

    float angleRadBend = osg::inDegrees(p.angleDegBend);
    if (length1 <= 1e-9 || length2 <= 1e-9) {
        length1 = std::sqrt(std::pow(p.length, 2.0f)
                / (1 + std::pow(p.lengthRate, 2.0f)
                - 2.0 * p.lengthRate * std::cos(angleRadBend)));
        length2 = length1 * p.lengthRate;
    } else {
        angleRadBend = std::acos((std::pow(length2, 2.0f) + std::pow(length1, 2.0f)
                                  - std::pow(p.length, 2.0f)) / (2.0f * length2 * length1));
    }
    // 大臂前端销到大臂根部销再到液压销的夹角
    float angleRadRoot = std::acos((std::pow(p.length, 2.0f) + std::pow(length1, 2.0f)
            - std::pow(length2, 2.0f)) / (2.0f * p.length * length1));
    float angleRadTip = std::acos(-1.0) - angleRadRoot - angleRadBend;

    osg::Vec3 rootPinPoint = osg::Vec3(0.0f, 0.0f, 0.0f);
    osg::Vec3 tipPinPoint = osg::Vec3(0.0f, p.length, 0.0f);
    osg::Vec3 hydraulicPinPoint = osg::Vec3(0.0f, length1 * std::cos(angleRadRoot),
                                            length1 * std::sin(angleRadRoot));

    osg::Vec3 rootPinUpPoint = osg::Vec3(rootPinPoint.x(),
                                         rootPinPoint.y() - pinRadius * std::sin(angleRadRoot),
                                         rootPinPoint.z() + pinRadius * std::cos(angleRadRoot));
    osg::Vec3 rootPinDownPoint = osg::Vec3(rootPinPoint.x(),
                                           rootPinPoint.y() + pinRadius * std::sin(angleRadRoot),
                                           rootPinPoint.z() - pinRadius * std::cos(angleRadRoot));

    osg::Vec3 tipPinUpPoint = osg::Vec3(tipPinPoint.x(),
                                        tipPinPoint.y() + pinRadius * std::sin(angleRadTip),
                                        tipPinPoint.z() + pinRadius * std::cos(angleRadTip));

    osg::Vec3 tipPinDownPoint = osg::Vec3(tipPinPoint.x(),
                                        tipPinPoint.y() - pinRadius * std::sin(angleRadTip),
                                        tipPinPoint.z() - pinRadius * std::cos(angleRadTip));

    osg::Vec3 hydraulicPinUpPoint = osg::Vec3(hydraulicPinPoint.x(),
                                              hydraulicPinPoint.y(),
                                              hydraulicPinPoint.z() + pinRadius * 2.0f);
    osg::Vec3 hydraulicPinDownPoint = osg::Vec3(hydraulicPinPoint.x(),
                                              hydraulicPinPoint.y(),
                                              hydraulicPinPoint.z() - pinRadius * 1.5f);

    ModelBuilder mesh;

    // 根部销
    mesh.cylinderX(rootPinPoint.x() - rootPinT * 0.5f + 0.001f, rootPinPoint.x() + rootPinT * 0.5f - 0.001f,
                   rootPinPoint.y(), rootPinPoint.z(),
                   pinRadius, p.bodyColor, 24);
    mesh.cylinderX(rootPinPoint.x() - rootPinT * 0.5f, rootPinPoint.x() + rootPinT * 0.5f,
                   rootPinPoint.y(), rootPinPoint.z(),
                   pinRadius * 0.6f, p.pinColor, 24);

    // 液压销
    mesh.cylinderX(hydraulicPinPoint.x() - tipPintT * 0.5f - 0.001f, hydraulicPinPoint.x() + tipPintT * 0.5f + 0.001f,
                   hydraulicPinPoint.y(), hydraulicPinPoint.z(),
                   pinRadius * 0.6f, p.pinColor, 24);

    // 前端销
    mesh.cylinderX(tipPinPoint.x() - tipPintT * 0.5f + 0.001f, tipPinPoint.x() + tipPintT * 0.5f - 0.001f,
                   tipPinPoint.y(), tipPinPoint.z(),
                   pinRadius, p.bodyColor, 24);
    mesh.cylinderX(tipPinPoint.x() - tipPintT * 0.5f, tipPinPoint.x() + tipPintT * 0.5f,
                   tipPinPoint.y(), tipPinPoint.z(),
                   pinRadius * 0.6f, p.pinColor, 24);

    // 大臂后半段
    mesh.plateCentered(osg::Vec3(rootPinUpPoint.x(), rootPinUpPoint.y(), rootPinUpPoint.z() - 0.001f),
                       osg::Vec3(rootPinDownPoint.x(), rootPinDownPoint.y(), rootPinDownPoint.z() + 0.001f),
                       osg::Vec3(hydraulicPinDownPoint.x(), hydraulicPinDownPoint.y(), hydraulicPinDownPoint.z() + 0.001f),
                       osg::Vec3(hydraulicPinUpPoint.x(), hydraulicPinUpPoint.y(), hydraulicPinUpPoint.z() - 0.001f),
                       tipPintT * 0.9f, p.bodyColor);
    mesh.plate(osg::Vec3(rootPinUpPoint.x() - rootPinT * 0.5f, rootPinUpPoint.y(), rootPinUpPoint.z()),
            osg::Vec3(rootPinUpPoint.x() + rootPinT * 0.5f, rootPinUpPoint.y(), rootPinUpPoint.z()),
            osg::Vec3(hydraulicPinUpPoint.x() + tipPintT * 0.45f, hydraulicPinUpPoint.y(), hydraulicPinUpPoint.z()),
            osg::Vec3(hydraulicPinUpPoint.x() - tipPintT * 0.45f, hydraulicPinUpPoint.y(), hydraulicPinUpPoint.z()),
               pinRadius * 0.1f, p.bodyColor);

    mesh.plate( osg::Vec3(rootPinDownPoint.x() + rootPinT * 0.5f , rootPinDownPoint.y(), rootPinDownPoint.z()),
                osg::Vec3(rootPinDownPoint.x() - rootPinT * 0.5f, rootPinDownPoint.y(), rootPinDownPoint.z()),
                osg::Vec3(hydraulicPinDownPoint.x() - tipPintT * 0.45f, hydraulicPinDownPoint.y(), hydraulicPinDownPoint.z()),
               osg::Vec3(hydraulicPinDownPoint.x() + tipPintT * 0.45f, hydraulicPinDownPoint.y(), hydraulicPinDownPoint.z()),
               pinRadius * 0.1f, p.bodyColor);

    // 大臂前半段
    mesh.plateCentered(tipPinUpPoint,
                       tipPinDownPoint,
                       hydraulicPinDownPoint,
                       hydraulicPinUpPoint,
                       tipPintT * 0.9f, p.bodyColor);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
