#pragma once

#include <Game/LiveActor/LiveActor.hpp>

class XanimePlayer;

namespace krp {
    class OnlinePlayerActor;

    class OnlinePlayerState {
    public:
        OnlinePlayerState();

        void createActor();
        void destroyActor();
        void reset();

        krp::OnlinePlayerActor* mActor;
        char mStageName[32];
        s32 mScenarioNo;
    };

    class OnlinePlayerActor : public LiveActor {
    public:
        OnlinePlayerActor(krp::OnlinePlayerState* pState);

        virtual void init(const JMapInfoIter& rIter);

        krp::OnlinePlayerState* mState;
        XanimePlayer* mXanimePlayer;
        XanimePlayer* mXanimePlayerUpper;
    };
}; // namespace krp
