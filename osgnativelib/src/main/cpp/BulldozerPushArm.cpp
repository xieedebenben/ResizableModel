#include "BulldozerPushArm.h"

#include <android/log.h>

#include <string>
#include <vector>

#include <osg/Group>
#include <osg/Vec3>

#include "ModelBuilder.h"

bool BulldozerPushArm::checkParams(const Params& p, std::string* reason) {
    auto fail = [reason](const char* msg) {
        if (reason) *reason = msg;
        return false;
    };
    if (p.armLength <= 0.0f) return fail("armLength must be > 0");
    if (p.width <= 0.0f || p.height <= 0.0f)
        return fail("width / height must be > 0");
    if (p.pinRadius <= 0.0f || p.crossTubeRadius <= 0.0f)
        return fail("pinRadius / crossTubeRadius must be > 0");
    return true;
}

osg::Group* BulldozerPushArm::build(const Params& p) {
    std::string why;
    if (!checkParams(p, &why)) {
        __android_log_print(ANDROID_LOG_WARN, "BulldozerPushArm",
                            "invalid params: %s", why.c_str());
    }
    ModelBuilder mesh;

    const float tipY = -p.dropY;
    const float tipZ = -p.armLength;

    // ---- 推杆主梁（略带下降角，截面向前端收窄）----
    std::vector<osg::Vec3> path;
    path.push_back(osg::Vec3(0.0f, 0.0f, 0.0f));
    path.push_back(osg::Vec3(0.0f, tipY * 0.5f, tipZ * 0.5f));
    path.push_back(osg::Vec3(0.0f, tipY, tipZ));
    mesh.beam(path, p.width, p.width * 0.85f,
              p.height, p.height * 0.85f, p.bodyColor);

    // ---- 两端铰点凸台与销轴 ----
    mesh.cylinderX(-p.width * 0.5f - 0.03f, p.width * 0.5f + 0.03f,
                   0.0f, 0.0f, p.crossTubeRadius, p.bodyColor, 14);
    mesh.cylinderX(-p.width * 0.5f - 0.03f, p.width * 0.5f + 0.03f,
                   tipY, tipZ, p.crossTubeRadius, p.bodyColor, 14);

    const float pinReach = p.width * 0.5f + 0.055f;
    mesh.cylinderX(-pinReach, pinReach, 0.0f, 0.0f,
                   p.pinRadius, p.pinColor, 14);
    mesh.cylinderX(-pinReach, pinReach, tipY, tipZ,
                   p.pinRadius, p.pinColor, 14);

    osg::Group* root = new osg::Group;
    root->addChild(mesh.node());
    return root;
}
