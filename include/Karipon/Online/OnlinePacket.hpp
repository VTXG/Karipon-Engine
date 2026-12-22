#pragma once

#include <JSystem/JGeometry/TVec.hpp>
#include <cstdio>
#include <revolution/os/OSTime.h>
#include <revolution/types.h>

namespace krp {
    enum OnlinePacketType {
        OnlinePacketType_Ping,

        OnlinePacketType_RoomJoin,
        OnlinePacketType_RoomCreate,
        OnlinePacketType_RoomInfo,

        OnlinePacketType_PlayerJoin,
        OnlinePacketType_PlayerLeave,
        OnlinePacketType_PlayerData,
        OnlinePacketType_PlayerStage,
    };

    class OnlinePacketStream {
    public:
        OnlinePacketStream();
        OnlinePacketStream(u8* pData, u32 size, u32 capacity) {
            attach(pData, size, capacity);
        }

        void attach(u8* pData, u32 size, u32 capacity);
        void read(void* pBuffer, u32 size);
        void write(const void* pBuffer, u32 size);
        void readString(char* pBuffer, u32 capacity);
        void writeString(const char* pBuffer, u32 capacity);
        void seek(u32 position) {
            mPosition = position;
        }

        template < typename T >
        void read(T* pData) {
            read(static_cast< void* >(pData), sizeof(*pData));
        }

        template < typename T >
        void write(const T* pData) {
            write(static_cast< const void* >(pData), sizeof(*pData));
        }

        u8* getData() const {
            return mData;
        }

        u32 getPosition() const {
            return mPosition;
        }

        u32 getSize() const {
            return mSize;
        }

        u32 getCapacity() const {
            return mCapacity;
        }

        bool isError() const {
            return mIsError;
        }

    private:
        u8* mData;
        u32 mPosition;
        u32 mSize;
        u32 mCapacity;
        bool mIsError;
    };

    template < u32 Capacity >
    class OnlineString {
    public:
        OnlineString() {
            clear();
        }

        char* get() const {
            return mData;
        }

        void set(const char* pString) {
            snprintf(mData, sizeof(mData), "%s", pString);
        }

        void clear() {
            mData[0] = '\0';
        }

        u32 length() const {
            return strlen(mData);
        }

        u32 capacity() const {
            return Capacity;
        }

    private:
        char mData[Capacity];
    };

    class OnlinePacketHeader {
    public:
        OnlinePacketHeader();
        OnlinePacketHeader(u8 type, u8 playerID);
        OnlinePacketHeader(krp::OnlinePacketStream& rStream) {
            read(rStream);
        }

        void read(krp::OnlinePacketStream& rStream);
        void write(krp::OnlinePacketStream& rStream);

        OSTime mTimestamp;
        u8 mType;
        u8 mPlayerID;
    };

    class OnlinePacketPlayerData {
    public:
        enum Flags {
            Flag_SimpleAnim = 1 << 0,
        };

        OnlinePacketPlayerData();
        OnlinePacketPlayerData(krp::OnlinePacketStream& rStream) {
            read(rStream);
        }

        void read(krp::OnlinePacketStream& rStream);
        void write(krp::OnlinePacketStream& rStream);

        void onFlag(Flags flags) {
            mFlags |= flags;
        }

        void offFlag(Flags flags) {
            mFlags &= ~flags;
        }

        bool isOnFlag(Flags flags) const {
            return (mFlags & flags) == flags;
        }

        u8 mFlags;
        TVec3f mPosition;
        TVec3f mRotation;
        TVec3f mScale;
        OnlineString< 32 > mAnimName;
        u32 mAnimHash;
        f32 mAnimFrame;
        f32 mAnimWeights[4];
        f32 mAnimRate;
    };

    class OnlinePacketPlayerStage {
    public:
        OnlinePacketPlayerStage();
        OnlinePacketPlayerStage(krp::OnlinePacketStream& rStream) {
            read(rStream);
        }

        void read(krp::OnlinePacketStream& rStream);
        void write(krp::OnlinePacketStream& rStream);

        OnlineString< 32 > mSceneName;
        OnlineString< 32 > mStageName;
        s32 mScenarioNo;
        s32 mSelectedScenarioNo;
    };
}; // namespace krp
