#include "Karipon/MapObj/SpikeStick.hpp"
#include <Game/LiveActor/Nerve.hpp>
#include <Game/Util/ActorMovementUtil.hpp>
#include <Game/Util/ActorSensorUtil.hpp>
#include <Game/Util/JMapUtil.hpp>
#include <Game/Util/LiveActorUtil.hpp>
#include <Game/Util/MathUtil.hpp>
#include <Game/Util/MtxUtil.hpp>
#include <Game/Util/ObjUtil.hpp>
#include <Game/Util/SoundUtil.hpp>

namespace {
    const f32 sCoordMoveStart = 0.05f;

    NEW_NERVE(SpikeStickNrvWait, krp::SpikeStick, Wait);
    NEW_NERVE(SpikeStickNrvMoveStart, krp::SpikeStick, MoveStart);
    NEW_NERVE(SpikeStickNrvMove, krp::SpikeStick, Move);
    NEW_NERVE(SpikeStickNrvMoveEnd, krp::SpikeStick, MoveEnd);
    NEW_NERVE(SpikeStickNrvMoveBack, krp::SpikeStick, MoveBack);
}; // namespace

namespace krp {
    SpikeStick::SpikeStick(const char* pName)
        : LiveActor(pName), mUp(0.0f), mFront(0.0f), mHomePosition(0.0f), mStopPosition(0.0f), mCoordMove(), mCoordRotate(), mStepDelay(),
          mStepWait(90), mStepMove(60), mStepMoveWait(60), mStepMoveBack(210), mMoveDistance(2000.0f) {}

    void SpikeStick::init(const JMapInfoIter& rIter) {
        MR::initDefaultPos(this, rIter);
        initModelManagerWithAnm("SpikeStick", nullptr, false);
        MR::connectToSceneNoSilhouettedMapObj(this);
        MR::initLightCtrl(this);

        MR::validateClipping(this);
        MR::setClippingTypeSphere(this, 2265.0f);
        MR::setGroupClipping(this, rIter, 16);

        MR::getJMapInfoArg0NoInit(rIter, &mStepDelay);
        MR::getJMapInfoArg1NoInit(rIter, &mStepWait);
        MR::getJMapInfoArg2NoInit(rIter, &mStepMove);
        MR::getJMapInfoArg3NoInit(rIter, &mStepMoveWait);
        MR::getJMapInfoArg4NoInit(rIter, &mStepMoveBack);
        MR::getJMapInfoArg5NoInit(rIter, &mMoveDistance);

        initHitSensor(1);
        MR::initCollisionParts(this, "SpikeStick", MR::addBodyMessageSensorMapObj(this), nullptr);

        TPos3f mtx;
        MR::makeMtxTR(mtx, this);

        mtx.getYDir(mUp);
        mtx.getZDir(mFront);
        mHomePosition = mPosition - mUp * mMoveDistance;
        mStopPosition = mPosition;

        initSound(4, false);
        initNerve(GET_NERVE_ANON(SpikeStickNrvWait));
        makeActorAppeared();
    }

    void SpikeStick::calcAndSetBaseMtx() {
        TPos3f mtx;
        MR::makeMtxUpFrontPos(&mtx, mUp, mFront, mHomePosition + (mStopPosition - mHomePosition) * mCoordMove);
        MR::rotateMtxLocalY(mtx, mCoordRotate * PI);
        MR::setBaseTRMtx(this, mtx);
    }

    void SpikeStick::updateMove(s32 end, f32 minMove, f32 maxMove, MovementEasing easingMove, f32 minRot, f32 maxRot, MovementEasing easingRot) {
        f32 step = static_cast< f32 >(getNerveStep());
        f32 stepEnd = static_cast< f32 >(end);

        mCoordMove = calcCoord(step, stepEnd, minMove, maxMove, easingMove);
        mCoordRotate = calcCoord(step, stepEnd, minRot, maxRot, easingRot);
    }

    void SpikeStick::updateMoveSound() {
        MR::startLevelSound(this, "SE_OJ_LV_METAL_LAND_MOVE");
    }

    void SpikeStick::exeWait() {
        if (mStepDelay > 0) {
            mStepDelay--;
            mSpine->mStep = 0;
            return;
        }

        if (MR::isStep(this, mStepWait)) {
            setNerve(GET_NERVE_ANON(SpikeStickNrvMoveStart));
        }
    }

    void SpikeStick::exeMoveStart() {
        if (MR::isFirstStep(this)) {
            MR::startSound(this, "SE_OJ_NUT_SHIP_BRIDGE_ST");
        }

        if (MR::isLessEqualStep(this, 30)) {
            updateMove(30, 0.0f, ::sCoordMoveStart, MovementEasing_None, 0.0f, 0.5f, MovementEasing_InOut);
        }

        if (MR::isStep(this, 60)) {
            setNerve(GET_NERVE_ANON(SpikeStickNrvMove));
        }
    }

    void SpikeStick::exeMove() {
        updateMove(mStepMove, ::sCoordMoveStart, 1.0f, MovementEasing_In, 0.5f, 2.0f, MovementEasing_In);
        updateMoveSound();

        if (MR::isStep(this, mStepMove)) {
            setNerve(GET_NERVE_ANON(SpikeStickNrvMoveEnd));
        }
    }

    void SpikeStick::exeMoveEnd() {
        if (MR::isFirstStep(this)) {
            MR::startSound(this, "SE_OJ_METAL_LAND_STOP");
            MR::shakeCameraNormal();
        }

        if (MR::isStep(this, mStepMoveWait)) {
            setNerve(GET_NERVE_ANON(SpikeStickNrvMoveBack));
        }
    }

    void SpikeStick::exeMoveBack() {
        updateMove(mStepMoveBack, 1.0f, 0.0f, MovementEasing_InOut, 2.0f, 0.0f, MovementEasing_InOut);
        updateMoveSound();

        if (MR::isStep(this, mStepMoveBack)) {
            setNerve(GET_NERVE_ANON(SpikeStickNrvWait));
        }
    }

    f32 SpikeStick::calcCoord(f32 step, f32 end, f32 min, f32 max, MovementEasing easing) {
        bool isReverse;

        if (min < max) {
            isReverse = false;
        } else {
            step = end - step;
            f32 tmp = max;
            max = min;
            min = tmp;
            isReverse = true;
        }

        f32 coord = MR::getInterpolateValue(step / end, min, max);

        switch (easing) {
        case MovementEasing_In:
            coord = MR::getEaseInValue(coord - min, min, max, max - min);
            break;
        case MovementEasing_InOut:
            coord = MR::getEaseInOutValue(coord - min, min, max, max - min);
            break;
        default:
            break;
        }

        return coord;
    }
}; // namespace krp
