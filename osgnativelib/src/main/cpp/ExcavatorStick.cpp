#include "ExcavatorStick.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool ExcavatorStick::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };

    return true;
}

osg::Group* ExcavatorStick::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "ExcavatorStick", "invalid params: %s", why.c_str());
    }

    float pinRadius = p.length * 0.05f; // 轴销半径
    float tipPintT = p.length * 0.1f;  // 销长度

    osg::Vec3 rootPinPoint = osg::Vec3(0.0f, 0.0f, 0.0f);
    osg::Vec3 tipPinPoint = osg::Vec3(0.0f, p.length, 0.0f);

    osg::Vec3 hydraulicPinPoint = osg::Vec3(0.0f, p.length * -0.15f, p.length * 0.1f);

    ModelBuilder mesh;

    // 根部销轴
    mesh.cylinderX(rootPinPoint.x() - tipPintT * 0.5f + 0.001f, rootPinPoint.x() + tipPintT * 0.5f - 0.001f,
                   rootPinPoint.y(), rootPinPoint.z(),
                   pinRadius, p.bodyColor, 24);
    mesh.cylinderX(rootPinPoint.x() - tipPintT * 0.5f, rootPinPoint.x() + tipPintT * 0.5f,
                   rootPinPoint.y(), rootPinPoint.z(),
                   pinRadius * 0.6f, p.pinColor, 24);

    // 前端销轴
    mesh.cylinderX(tipPinPoint.x() - tipPintT * 0.5f + 0.001f, tipPinPoint.x() + tipPintT * 0.5f - 0.001f,
                   tipPinPoint.y(), tipPinPoint.z(),
                   pinRadius, p.bodyColor, 24);
    mesh.cylinderX(tipPinPoint.x() - tipPintT * 0.5f, tipPinPoint.x() + tipPintT * 0.5f,
                   tipPinPoint.y(), tipPinPoint.z(),
                   pinRadius * 0.6f, p.pinColor, 24);

    // 液压销轴
    mesh.cylinderX(hydraulicPinPoint.x() - tipPintT * 0.5f + 0.001f, hydraulicPinPoint.x() + tipPintT * 0.5f - 0.001,
                   hydraulicPinPoint.y(), hydraulicPinPoint.z(),
                   pinRadius, p.bodyColor, 24);
    // 大臂后半段
    std::vector<osg::Vec3> polePoints;
    polePoints.push_back(osg::Vec3(tipPinPoint.x(), tipPinPoint.y(), tipPinPoint.z() + pinRadius));
    polePoints.push_back(osg::Vec3(tipPinPoint.x(), tipPinPoint.y(), tipPinPoint.z() - pinRadius));
    polePoints.push_back(osg::Vec3(rootPinPoint.x(), rootPinPoint.y(), rootPinPoint.z() - pinRadius));
    polePoints.push_back(osg::Vec3(hydraulicPinPoint.x(), hydraulicPinPoint.y(), hydraulicPinPoint.z() - pinRadius));
    polePoints.push_back(osg::Vec3(hydraulicPinPoint.x(), hydraulicPinPoint.y(), hydraulicPinPoint.z() + pinRadius));
    mesh.plateCentered(polePoints, tipPintT * 0.9f, p.bodyColor);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
