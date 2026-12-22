#pragma once

#include "Karipon/Online/OnlinePacket.hpp"
#include <Game/LiveActor/LiveActor.hpp>

class SceneControlInfo;
class XanimePlayer;

namespace krp {
    class OnlinePlayerActor;

    class OnlinePlayerState {
    public:
        OnlinePlayerState();

        void createActor();
        void destroyActor();
        void reset();

        bool trySyncWithSceneControlInfo(SceneControlInfo& rSceneControlInfo);

        krp::OnlinePlayerActor* mActor;
        krp::OnlinePacketPlayerStage mStageInfo;
        OSTime mLastPlayerDataTime;
        OSTime mLastPlayerStageTime;
    };

    class OnlinePlayerActor : public LiveActor {
    public:
        OnlinePlayerActor(krp::OnlinePlayerState& rState);

        virtual void init(const JMapInfoIter& rIter);

        void changeAnimationSimple(const char* pName);
        void changeAnimationHash(u32 hash);
        void setAnimationParams(f32 frame, f32 rate, const f32* pWeights);

        krp::OnlinePlayerState& mState;
        XanimePlayer* mXanimePlayer;
        XanimePlayer* mXanimePlayerUpper;
        bool mHasJetTurtle;
    };
}; // namespace krp
