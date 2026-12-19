#include "Karipon/Online/OnlineManager.hpp"
#include "Karipon/Online/OnlinePacket.hpp"
#include <Game/Animation/XanimePlayer.hpp>
#include <Game/LiveActor/ModelManager.hpp>
#include <Game/LiveActor/Nerve.hpp>
#include <Game/Player/MarioAccess.hpp>
#include <Game/Player/MarioActor.hpp>
#include <Game/Util/HashUtil.hpp>
#include <Game/Util/MemoryUtil.hpp>
#include <Game/Util/MtxUtil.hpp>
#include <Game/Util/NerveUtil.hpp>
#include <JSystem/JKernel/JKRExpHeap.hpp>

namespace {
    NEW_NERVE(OnlineManagerNrvDisconnected, krp::OnlineManager, Disconnected);
    NEW_NERVE(OnlineManagerNrvConnecting, krp::OnlineManager, Connecting);
    NEW_NERVE(OnlineManagerNrvConnected, krp::OnlineManager, Connected);
}; // namespace

namespace krp {
    OnlineManager::OnlineManager() : NerveExecutor("OnlineManager"), mSocket(-1), mServerAddress(), mPacketBat(cPacketCount) {
        mPacketArena = new (MR::getStationedHeapNapa(), cPacketAlign) u8[cPacketBufferSize * cPacketCount];
        mRecvBuffer = allocPacket();
        mSendBuffer = allocPacket();

        initNerve(GET_NERVE_ANON(OnlineManagerNrvDisconnected));
    }

    void OnlineManager::init() {
        if (isNerve(GET_NERVE_ANON(OnlineManagerNrvDisconnected))) {
            setNerve(GET_NERVE_ANON(OnlineManagerNrvConnecting));
        }
    }

    void OnlineManager::close() {
        if (!isNerve(GET_NERVE_ANON(OnlineManagerNrvDisconnected))) {
            krp::NetworkFunction::close();
            setNerve(GET_NERVE_ANON(OnlineManagerNrvDisconnected));
        }
    }

    void OnlineManager::update() {
        updateNerve();
    }

    void OnlineManager::exeDisconnected() {}

    void OnlineManager::exeConnecting() {
        if (MR::isFirstStep(this)) {
            krp::NetworkFunction::init();
        }

        krp::NetworkState state = krp::NetworkFunction::getState();
        if (state == krp::NetworkState_Initializing) {
            return;
        }

        IOSError err = krp::NetworkFunction::getError();
        if (err >= 0) {
            mSocket = err = krp::NetworkFunction::initSocket(SO_AF_INET, SO_SOCK_DGRAM, 0);
            if (err >= 0) {
                setNerve(GET_NERVE_ANON(OnlineManagerNrvConnected));
                return;
            }
        }

        // TODO error handling
        close();
    }

    void OnlineManager::exeConnected() {
        for (u32 i = 0; i < 30; i++) {
            IOSError err = krp::NetworkFunction::recv(mSocket, mRecvBuffer, cPacketBufferSize, SO_MSG_NONBLOCK);
            if (err < 0) {
                break;
            }

            krp::OnlinePacketStream stream(mRecvBuffer, err, cPacketBufferSize);
            krp::OnlinePacketHeader header(stream);

            switch (header.mType) {
            case OnlinePacketType_Ping:
                break;
            case OnlinePacketType_RoomInfo:
                break;
            // case OnlinePacketType_RoomJoin:
            // case OnlinePacketType_RoomCreate:
            case OnlinePacketType_PlayerJoin:
                break;
            case OnlinePacketType_PlayerLeave:
                break;
            case OnlinePacketType_PlayerData:
                recvPlayerData(stream, header);
                break;
            case OnlinePacketType_PlayerStage:
                break;
            }
        }
    }

    u8* OnlineManager::allocPacket() {
        s32 i = 0;
        for (; i < mPacketBat.size(); i++) {
            if (!mPacketBat.isOn(i)) {
                break;
            }
        }

        if (i == mPacketBat.size()) {
            return nullptr;
        }

        mPacketBat.set(i, true);
        return mPacketArena + cPacketBufferSize;
    }

    void OnlineManager::freePacket(u8* pData) {
        s32 i = (mPacketArena - pData) / cPacketBufferSize;
        if (i < 0 || i >= mPacketBat.size()) {
            return;
        }

        mPacketBat.set(i, false);
    }

    void OnlineManager::recvPlayerData(krp::OnlinePacketStream& rStream, krp::OnlinePacketHeader& rHeader) {
        krp::OnlinePacketPlayerData playerData(rStream);
    }

    void OnlineManager::sendPlayerData() {
        krp::OnlinePacketPlayerData playerData;

        MarioActor* marioActor = MarioAccess::getPlayerActor();
        TPos3f baseMtx = marioActor->getBaseMtx();
        baseMtx.getTrans(playerData.mPosition);
        baseMtx.getEulerXYZ(playerData.mRotation);
        baseMtx.getScale(playerData.mScale);

        XanimePlayer* animePlayer = marioActor->mModelManager->mXanimePlayer;
        if (animePlayer->isAnimationRunSimple()) {
            playerData.onFlag(krp::OnlinePacketPlayerData::Flag_SimpleAnim);
            playerData.mAnimName.set(animePlayer->getCurrentBckName());
            playerData.mAnimHash = 0;
        } else {
            playerData.offFlag(krp::OnlinePacketPlayerData::Flag_SimpleAnim);
            playerData.mAnimName.clear();
            playerData.mAnimHash = MR::getHashCode(animePlayer->getCurrentAnimationName());
        }

        playerData.mAnimFrame = animePlayer->tellAnimationFrame();
        playerData.mAnimRate = animePlayer->getRate();

        for (u32 i = 0; i < ARRAY_SIZE(playerData.mAnimWeights); i++) {
            playerData.mAnimWeights[i] = animePlayer->mWeights[i];
        }
    }
}; // namespace krp
