//
// Created by 10414 on 2026/12/31.
//

#ifndef OSGANDROIDDEMO_ROLLERARM_H
#define OSGANDROIDDEMO_ROLLERARM_H

#include <string>

#include <osg/Group>
#include <osg/Vec4>

class RollerArm {
public:
    struct Params {
        float radius           = 0.60f;  // 钢轮半径
        float width            = 1.70f;  // 钢轮宽度（X）
        float length           = 1.00f;  // 钢轮到连接点长度
        float thickness        = 0.03f;  // 板厚

        osg::Vec4 bodyColor  = osg::Vec4(1.00f, 0.85f, 0.14f, 1.0f);
        osg::Vec4 pinColor   = osg::Vec4(0.72f, 0.74f, 0.77f, 1.0f);
    };

    /** 参数合理性检查（只校验，不修改参数、不创建几何）。 */
    static bool checkParams(const Params& params, std::string* reason = nullptr);

    /** 根据参数构建压路机车身，返回可直接加入场景的 Group。 */
    static osg::Group* build(const Params& params);
};


#endif //OSGANDROIDDEMO_ROLLERARM_H
