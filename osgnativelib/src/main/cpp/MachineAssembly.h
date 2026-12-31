#ifndef MACHINE_ASSEMBLY_H
#define MACHINE_ASSEMBLY_H

// ============================================================================
// MachineAssembly.h — 新增工程机械的静态装配示例（仅用于快速预览）
//
// 按各部件头文件中声明的局部坐标系与铰点，把零件串成一台完整机器。
// 不含液压油缸与运动学解算，所有位姿都是默认静态姿态；需要动画时只需
// 把对应部件包进 osg::MatrixTransform 并改矩阵即可。
// ============================================================================

#include <osg/Group>
#include <osg/Matrix>
#include <osg/MatrixTransform>
#include <osg/Node>
#include <osg/Vec3>

#include "BulldozerBlade.h"
#include "BulldozerBody.h"
#include "BulldozerPushArm.h"
#include "ExcavatorCrawlerBody.h"
#include "ExcavatorBoom.h"
#include "ExcavatorBucket.h"
#include "ExcavatorHydraulicWrist.h"
#include "ExcavatorStick.h"
#include "ExcavatorTiltWrist.h"
#include "GraderBlade.h"
#include "GraderBody.h"
#include "RollerBody.h"
#include "RollerDrum.h"
#include "RollerArm.h"

namespace MachineAssembly {

/** 把子节点放到指定平移位置，返回可直接 addChild 的 MatrixTransform。 */
inline osg::MatrixTransform* placed(osg::Node* child, const osg::Vec3& pos) {
    osg::ref_ptr<osg::MatrixTransform> xf = new osg::MatrixTransform;
    xf->setMatrix(osg::Matrix::translate(pos));
    xf->addChild(child);
    return xf.release();
}

/** 挖掘机：车身 -> 大臂 -> 小臂 -> 液压手腕 -> 倾斜手腕 -> 铲斗。 */
inline osg::Group* buildExcavator() {
    ExcavatorCrawlerBody::Params bodyP;
    ExcavatorBoom::Params boomP;
    ExcavatorStick::Params stickP;
    ExcavatorHydraulicWrist::Params hydroP;
    ExcavatorTiltWrist::Params tiltP;
    ExcavatorBucket::Params bucketP;

    osg::ref_ptr<osg::Group> root = new osg::Group;
    root->addChild(ExcavatorCrawlerBody::build(bodyP));

    //const osg::Vec3 boomFoot(0.0f, bodyP.boomFootY, bodyP.boomFootZ);
    const osg::Vec3 boomFoot(0.0f, 0.0f, 0.0f);
    const osg::Vec3 boomTip = boomFoot;// + osg::Vec3(0.0f, boomP.tipRiseY, -boomP.tipReachZ);
    const osg::Vec3 stickTip = boomTip;// + osg::Vec3(0.0f, -stickP.tipDropY, -stickP.tipReachZ);
    const osg::Vec3 hydroTip = stickTip + osg::Vec3(0.0f, -hydroP.length, 0.0f);
    const osg::Vec3 tiltTip = hydroTip + osg::Vec3(0.0f, -tiltP.length, 0.0f);

    root->addChild(placed(ExcavatorBoom::build(boomP), boomFoot));
    root->addChild(placed(ExcavatorStick::build(stickP), boomTip));
    root->addChild(placed(ExcavatorHydraulicWrist::build(hydroP), stickTip));
    root->addChild(placed(ExcavatorTiltWrist::build(tiltP), hydroTip));
    root->addChild(placed(ExcavatorBucket::build(bucketP), tiltTip));
    return root.release();
}

/** 平地机：车身 + 牵引架前端铲刀。 */
inline osg::Group* buildGrader() {
    GraderBody::Params bodyP;
    GraderBlade::Params bladeP;

    osg::ref_ptr<osg::Group> root = new osg::Group;
    root->addChild(GraderBody::build(bodyP));
    root->addChild(placed(GraderBlade::build(bladeP),
                          osg::Vec3(0.0f, bodyP.drawbarY, bodyP.drawbarFrontZ)));
    return root.release();
}

/** 推土机：车身 + 左右推杆 + 铲刀。 */
inline osg::Group* buildBulldozer() {
    BulldozerBody::Params bodyP;
    BulldozerPushArm::Params armP;
    BulldozerBlade::Params bladeP;

    osg::ref_ptr<osg::Group> root = new osg::Group;
    root->addChild(BulldozerBody::build(bodyP));

    for (int sx = -1; sx <= 1; sx += 2) {
        const osg::Vec3 armFoot(sx * bodyP.pushPinX, bodyP.pushPinY, bodyP.pushPinZ);
        root->addChild(placed(BulldozerPushArm::build(armP), armFoot));
    }
    const osg::Vec3 bladePos(0.0f,
                             bodyP.pushPinY - armP.dropY,
                             bodyP.pushPinZ - armP.armLength - 0.24f);
    root->addChild(placed(BulldozerBlade::build(bladeP), bladePos));
    return root.release();
}

/** 压路机：车身 + 前部钢轮（钢轮轴心放在地面以上一个钢轮半径处，叉架销与车身铰座对齐）。 */
inline osg::Group* buildRoller() {
    RollerBody::Params bodyP;
    RollerArm::Params armP;
    RollerDrum::Params drumP;

    osg::ref_ptr<osg::Group> root = new osg::Group;
    root->addChild(RollerArm::build(armP));
    root->addChild(RollerBody::build(bodyP));


    const osg::Vec3 drumCenter(0.0f, 0.0f, bodyP.hingeZ);
    root->addChild(placed(RollerDrum::build(drumP), drumCenter));
    return root.release();
}

}  // namespace MachineAssembly

#endif  // MACHINE_ASSEMBLY_H
