#include "Karipon/Online/OnlinePlayer.hpp"
#include <Game/Animation/XanimeCore.hpp>
#include <Game/Animation/XanimePlayer.hpp>
#include <Game/LiveActor/ModelManager.hpp>
#include <Game/System/GameSystemSceneController.hpp>
#include <Game/Util/ActorSensorUtil.hpp>
#include <Game/Util/ActorShadowUtil.hpp>
#include <Game/Util/DemoUtil.hpp>
#include <Game/Util/JointUtil.hpp>
#include <Game/Util/LiveActorUtil.hpp>
#include <Game/Util/ObjUtil.hpp>
#include <Game/Util/PlayerUtil.hpp>
#include <Game/Util/StringUtil.hpp>

namespace krp {
    OnlinePlayerState::OnlinePlayerState() {
        reset();
    }

    void OnlinePlayerState::createActor() {
        if (mActor == nullptr) {
            mActor = new krp::OnlinePlayerActor(*this);
            mActor->initWithoutIter();
        }
    }

    void OnlinePlayerState::destroyActor() {
        if (mActor != nullptr) {
            delete mActor;
            mActor = nullptr;
        }
    }

    void OnlinePlayerState::reset() {
        mStageInfo = OnlinePacketPlayerStage();
        mLastPlayerDataTime = 0;
        mLastPlayerStageTime = 0;
    }

    bool OnlinePlayerState::trySyncWithSceneControlInfo(SceneControlInfo& rSceneControlInfo) {
        bool updated = false;

        if (MR::isEqualString(mStageInfo.mSceneName.get(), rSceneControlInfo.mScene)) {
            mStageInfo.mSceneName.set(rSceneControlInfo.mScene);
            updated = true;
        }

        if (MR::isEqualString(mStageInfo.mStageName.get(), rSceneControlInfo.mStage)) {
            mStageInfo.mStageName.set(rSceneControlInfo.mStage);
            updated = true;
        }

        if (mStageInfo.mScenarioNo != rSceneControlInfo.mScenarioNo) {
            mStageInfo.mScenarioNo = rSceneControlInfo.mScenarioNo;
            updated = true;
        }

        if (mStageInfo.mSelectedScenarioNo != rSceneControlInfo.mSelectedScenarioNo) {
            mStageInfo.mSelectedScenarioNo = rSceneControlInfo.mSelectedScenarioNo;
            updated = true;
        }

        return updated;
    }

    OnlinePlayerActor::OnlinePlayerActor(krp::OnlinePlayerState& rState)
        : LiveActor("OnlinePlayerActor"), mState(rState), mXanimePlayer(), mXanimePlayerUpper(), mHasJetTurtle() {}

    void OnlinePlayerActor::init(const JMapInfoIter& rIter) {
        mPosition.zero();
        mRotation.zero();
        mScale.set(1.0f);

        initModelManagerWithAnm("GhostMario", nullptr, true);

        XanimeResourceTable* pResourceTable = MR::getPlayerXanimeResource();
        mXanimePlayer = new XanimePlayer(mModelManager->getJ3DModel(), pResourceTable);
        mXanimePlayer->duplicateSimpleGroup();
        mModelManager->mXanimePlayer = mXanimePlayer;
        mXanimePlayer->setDefaultAnimation("基本");
        mXanimePlayer->getCore()->enableJointTransform(mModelManager->getJ3DModelData());
        mXanimePlayerUpper = new XanimePlayer(mModelManager->getJ3DModel(), pResourceTable, mXanimePlayer);
        mXanimePlayerUpper->changeAnimation("基本");

        initHitSensor(1);
        MR::addHitSensorMapObj(this, "body", 32, 100.0f, TVec3f(0.0f, 0.0f, 0.0f));

        MR::initShadowVolumeSphere(this, 50.0f);
        MR::validateShadow(this, nullptr);
        MR::calcGravity(this);
        MR::onCalcShadow(this, nullptr);
        MR::onCalcShadowDropGravity(this, nullptr);

        MR::invalidateClipping(this);
        MR::connectToSceneMapObjStrongLight(this);
        MR::registerDemoSimpleCastAll(this);

        MR::connectToSceneMapObj(this);
        makeActorAppeared();

        MR::startBtk(this, "GhostMario");
        MR::startBrk(this, "GhostMario");
        // updateVisibility();
    }

    void OnlinePlayerActor::changeAnimationSimple(const char* pName) {
        MR::startBck(this, pName);

        if (mXanimePlayer->_20->mAttribute == 0) {
            mXanimePlayer->_20->mAttribute = 1;
        }

        bool isSpecialAnim = false;
        if (strcmp(pName, "基本") == 0) {
            isSpecialAnim = true;
        } else if (strcmp(pName, "壁押し") == 0) {
            isSpecialAnim = true;
        } else if (strcmp(pName, "しゃがみ歩き") == 0) {
            isSpecialAnim = true;
        } else if (strcmp(pName, "がんばり走り") == 0) {
            isSpecialAnim = true;
        }

        if (!isSpecialAnim) {
            mXanimePlayer->_20->mAttribute = 1;
        }
    }

    void OnlinePlayerActor::changeAnimationHash(u32 hash) {
        mXanimePlayer->changeAnimationByHash(hash);

        bool isSpecialAnim = false;
        const char* animName = mXanimePlayer->getCurrentAnimationName();
        if (strcmp(animName, "基本") == 0) {
            isSpecialAnim = true;
        }
        if (strcmp(animName, "壁押し") == 0) {
            isSpecialAnim = true;
        }
        if (strcmp(animName, "しゃがみ歩き") == 0) {
            isSpecialAnim = true;
        }
        if (strcmp(animName, "がんばり走り") == 0) {
            isSpecialAnim = true;
        }
        if (strcmp(animName, "スケートアクセルジャンプ") == 0) {
            isSpecialAnim = true;
        }
        if (strcmp(animName, "スケートジャンプ2") == 0) {
            isSpecialAnim = true;
        }
        if (strcmp(animName, "スケートジャンプ3") == 0) {
            isSpecialAnim = true;
        }

        if (strstr(animName, "水泳ジェット") != nullptr) {
            mHasJetTurtle = true;
        } else if (strstr(animName, "カメ持ち") != nullptr) {
            mHasJetTurtle = true;
        } else if (strstr(animName, "投げ") != nullptr) {
            mHasJetTurtle = false;
            mXanimePlayerUpper->stopAnimation();
            MR::getJoint(this, "Spine1")->setMtxCalc(nullptr);
        }

        if (mHasJetTurtle && (strcmp(animName, "基本") != 0 || strcmp(animName, "ジャンプ") != 0)) {
            mXanimePlayerUpper->changeAnimation("ひろいウエイト");
            mXanimePlayerUpper->overWriteMtxCalc(MR::getJointIndex(this, "PartsControl"));
        }

        if (!isSpecialAnim) {
            mXanimePlayer->_20->mAttribute = 1;
        }
    }

    void OnlinePlayerActor::setAnimationParams(f32 frame, f32 rate, const f32* pWeights) {
        mXanimePlayer->_20->setFrame(frame);
        mXanimePlayer->_20->setRate(rate);

        for (u32 i = 0; i < 4; i++) {
            mXanimePlayer->changeTrackWeight(i, pWeights[i]);
        }
    }
}; // namespace krp
