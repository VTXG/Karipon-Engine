#include "Karipon/Online/OnlineManager.hpp"
#include "Karipon/Online/OnlinePacket.hpp"
#include "Karipon/System/NetworkFunction.hpp"
#include <Game/Animation/XanimePlayer.hpp>
#include <Game/LiveActor/ModelManager.hpp>
#include <Game/LiveActor/Nerve.hpp>
#include <Game/Player/MarioAccess.hpp>
#include <Game/Player/MarioActor.hpp>
#include <Game/System/GameSystem.hpp>
#include <Game/System/GameSystemSceneController.hpp>
#include <Game/Util/HashUtil.hpp>
#include <Game/Util/MemoryUtil.hpp>
#include <Game/Util/MtxUtil.hpp>
#include <Game/Util/NerveUtil.hpp>
#include <Game/Util/SceneUtil.hpp>
#include <Game/Util/SingletonHolder.hpp>
#include <JSystem/JKernel/JKRExpHeap.hpp>

namespace {
    NEW_NERVE(OnlineManagerNrvDisconnected, krp::OnlineManager, Disconnected);
    NEW_NERVE(OnlineManagerNrvConnecting, krp::OnlineManager, Connecting);
    NEW_NERVE(OnlineManagerNrvConnected, krp::OnlineManager, Connected);

    GameSystemSceneController* getSceneController() {
        return SingletonHolder< GameSystem >::get()->mSceneController;
    }
}; // namespace

namespace krp {
    OnlineManager::OnlineManager() : NerveExecutor("OnlineManager"), mSocket(-1), mServerAddress(), mPacketBat(cPacketCount) {
        krp::NetworkFunction::setup();

        mPacketArena = new (MR::getStationedHeapGDDR3(), cPacketAlign) u8[cPacketBufferSize * cPacketCount];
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
        if (isNerve(GET_NERVE_ANON(OnlineManagerNrvDisconnected))) {
            return;
        }

        if (mSocket >= 0) {
            krp::NetworkFunction::close(mSocket);
        }

        mSocket = -1;
        krp::NetworkFunction::closeSystem();
        setNerve(GET_NERVE_ANON(OnlineManagerNrvDisconnected));
    }

    void OnlineManager::update() {
        updateNerve();
    }

    bool OnlineManager::isDisconnected() const {
        return isNerve(GET_NERVE_ANON(OnlineManagerNrvDisconnected));
    }

    bool OnlineManager::isConnecting() const {
        return isNerve(GET_NERVE_ANON(OnlineManagerNrvConnecting));
    }

    bool OnlineManager::isConnected() const {
        return isNerve(GET_NERVE_ANON(OnlineManagerNrvConnected));
    }

    void OnlineManager::exeDisconnected() {}

    void OnlineManager::exeConnecting() {
        if (MR::isFirstStep(this)) {
            krp::NetworkFunction::initSystem();
        }

        krp::NetworkState state = krp::NetworkFunction::getState();
        if (state == krp::NetworkState_Initializing) {
            return;
        }

        IOSError err = krp::NetworkFunction::getError();
        if (err >= 0 && initSocket()) {
            setNerve(GET_NERVE_ANON(OnlineManagerNrvConnected));
            return;
        }

        // TODO error handling
        close();
    }

    void OnlineManager::exeConnected() {
        for (u32 i = 0; i < 30; i++) {
            IOSError err = krp::NetworkFunction::recv(mSocket, mRecvBuffer, cPacketBufferSize);
            if (err == krp::SO_ERR_AGAIN) {
                break;
            }

            if (err < 0) {
                break;
            }

            krp::OnlinePacketStream stream(mRecvBuffer, err, cPacketBufferSize);
            krp::OnlinePacketHeader header(stream);
            if (stream.isError()) {
                continue;
            }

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

    bool OnlineManager::initSocket() {
        IOSFd fd = krp::NetworkFunction::socket(krp::SO_AF_INET, krp::SO_SOCK_DGRAM, 0);
        if (fd < 0) {
            return false;
        }

        IOSError err = krp::NetworkFunction::fcntl(fd, krp::SO_F_SETFL, krp::SO_O_NONBLOCK);
        if (err >= 0) {
            krp::SockAddress address;
            address.mIP = 0;
            address.mPort = 0;
            err = krp::NetworkFunction::bind(fd, address);
        }

        if (err < 0) {
            krp::NetworkFunction::close(fd);
            return false;
        }

        mSocket = fd;
        return true;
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
        // TODO: replace with proper OnlinePlayerState fetch
        OnlinePlayerState& state = mRoom.mPlayerStates[rHeader.mPlayerID];
        if (rHeader.mTimestamp < state.mLastPlayerDataTime) {
            return;
        }

        state.mLastPlayerDataTime = rHeader.mTimestamp;

        krp::OnlinePacketPlayerData playerData(rStream);
        if (rStream.isError()) {
            return;
        }

        krp::OnlinePlayerActor* actor = state.mActor;
        if (actor != nullptr) {
            actor->mPosition = playerData.mPosition;
            actor->mRotation = playerData.mRotation;
            actor->mScale = playerData.mScale;

            if (playerData.isOnFlag(krp::OnlinePacketPlayerData::Flag_SimpleAnim)) {
                actor->changeAnimationSimple(playerData.mAnimName.get());
            } else {
                actor->changeAnimationHash(playerData.mAnimHash);
            }

            actor->setAnimationParams(playerData.mAnimFrame, playerData.mAnimRate, playerData.mAnimWeights);
        }
    }

    void OnlineManager::recvPlayerStage(krp::OnlinePacketStream& rStream, krp::OnlinePacketHeader& rHeader) {
        // TODO: replace with proper OnlinePlayerState fetch
        OnlinePlayerState& state = mRoom.mPlayerStates[rHeader.mPlayerID];
        if (rHeader.mTimestamp < state.mLastPlayerStageTime) {
            return;
        }

        state.mLastPlayerStageTime = rHeader.mTimestamp;
        state.mStageInfo.read(rStream);
    }

    void OnlineManager::updatePlayerData() {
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

        krp::OnlinePacketStream stream(mSendBuffer, 0, sizeof(cPacketBufferSize));
        krp::OnlinePacketHeader header(krp::OnlinePacketType_PlayerData, -1);
        header.write(stream);
        playerData.write(stream);

        if (stream.isError()) {
            return;
        }

        // TODO error handling
        IOSError err = krp::NetworkFunction::send(mSocket, stream.getData(), stream.getSize(), SO_MSG_NONE, &mServerAddress);
    }

    void OnlineManager::updatePlayerStage() {
        // TODO: replace with proper OnlinePlayerState fetch
        OnlinePlayerState& state = mRoom.mPlayerStates[0];
        if (!state.trySyncWithSceneControlInfo(getSceneController()->mCurrSceneControlInfo)) {
            return;
        }

        krp::OnlinePacketStream stream(mSendBuffer, 0, sizeof(cPacketBufferSize));
        krp::OnlinePacketHeader header(krp::OnlinePacketType_PlayerStage, -1);
        header.write(stream);
        state.mStageInfo.write(stream);

        if (stream.isError()) {
            return;
        }
    }
}; // namespace krp
