#pragma once

#include "Karipon/Online/OnlinePlayer.hpp"
#include "Karipon/System/NetworkFunction.hpp"
#include <Game/System/NerveExecutor.hpp>
#include <Game/Util/Array.hpp>
#include <Game/Util/BitArray.hpp>

namespace krp {
    class OnlinePacketStream;
    class OnlinePacketHeader;

    class OnlineManager : public NerveExecutor {
    public:
        static const int cPacketAlign = 32;
        static const int cPacketCount = 32;
        static const int cPacketBufferSize = ALIGN_NEXT(0x100, cPacketAlign);

        static const int cPlayerCountMax = 4;

        OnlineManager();

        void init();
        void close();
        void update();

        void exeDisconnected();
        void exeConnecting();
        void exeConnected();

        u8* allocPacket();
        void freePacket(u8* pData);

        void recvPlayerData(krp::OnlinePacketStream& rStream, krp::OnlinePacketHeader& rHeader);
        void sendPlayerData();

        IOSFd mSocket;
        SockAddress mServerAddress;

        MR::BitArray mPacketBat;
        u8* mPacketArena;
        u8* mRecvBuffer;
        u8* mSendBuffer;

        struct {
            MR::FixedArray< OnlinePlayerState, cPlayerCountMax > mPlayerStates;
        } mRoom;
    };
}; // namespace krp
