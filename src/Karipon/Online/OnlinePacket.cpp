#include "Karipon/Online/OnlinePacket.hpp"
#include "JSystem/JGeometry/TVec.hpp"
#include <Game/Util/MathUtil.hpp>
#include <cstring>

namespace {
    static const f32 cPackedRotationMax = static_cast< f32 >(0xFFFF);

    u16 packRotation(f32 v) {
        return static_cast< u16 >(MR::repeat(v, 0.0f, TWO_PI) / TWO_PI * cPackedRotationMax);
    }

    f32 unpackRotation(u16 v) {
        return static_cast< f32 >(v) / cPackedRotationMax * TWO_PI;
    }
}; // namespace

namespace krp {
    OnlinePacketStream::OnlinePacketStream() : mData(), mPosition(), mSize(), mCapacity(), mIsError() {}

    void OnlinePacketStream::attach(u8* pData, u32 size, u32 capacity) {
        mData = pData;
        mPosition = 0;
        mSize = size;
        mCapacity = capacity;
        mIsError = false;
    }

    void OnlinePacketStream::read(void* pBuffer, u32 size) {
        if (size == 0) {
            return;
        }

        u32 newPosition = mPosition + size;
        if (newPosition > mSize) {
            mPosition = mSize;
            mIsError = true;
            return;
        }

        memcpy(pBuffer, mData + mPosition, size);
        mPosition = newPosition;
    }

    void OnlinePacketStream::write(const void* pBuffer, u32 size) {
        if (size == 0) {
            return;
        }

        u32 newPosition = mPosition + size;
        if (newPosition > mCapacity) {
            mPosition = mCapacity;
            mIsError = true;
            return;
        }

        memcpy(mData + mPosition, pBuffer, size);
        mPosition = newPosition;

        if (mSize < newPosition) {
            mSize = newPosition;
        }
    }

    void OnlinePacketStream::readString(char* pBuffer, u32 capacity) {
        if (capacity == 0) {
            return;
        }

        u32 size = 0;
        bool isEnd = false;

        while (mPosition < mSize) {
            u8 c = mData[mPosition++];

            if (c == '\0') {
                isEnd = true;
                break;
            }

            if (size < capacity - 1) {
                pBuffer[size++] = c;
            }
        }

        pBuffer[size] = '\0';

        if (!isEnd) {
            mIsError = true;
        }
    }

    void OnlinePacketStream::writeString(const char* pBuffer, u32 capacity) {
        if (capacity == 0) {
            return;
        }

        u32 size = 0;
        while (size < capacity - 1 && pBuffer[size] != '\0') {
            size++;
        }

        write(pBuffer, size);

        if (!mIsError) {
            u8 null = 0;
            write(&null, sizeof(null));
        }
    }

    OnlinePacketHeader::OnlinePacketHeader() : mTimestamp(), mType(), mPlayerID() {}

    OnlinePacketHeader::OnlinePacketHeader(u8 type, u8 playerID) : mTimestamp(OSGetTime()), mType(type), mPlayerID(playerID) {}

    void OnlinePacketHeader::read(krp::OnlinePacketStream& rStream) {
        rStream.read(&mTimestamp);
        rStream.read(&mType);
        rStream.read(&mPlayerID);
    }

    void OnlinePacketHeader::write(krp::OnlinePacketStream& rStream) {
        rStream.write(&mTimestamp);
        rStream.write(&mType);
        rStream.write(&mPlayerID);
    }

    OnlinePacketPlayerData::OnlinePacketPlayerData()
        : mFlags(), mPosition(0.0f), mRotation(0.0f), mScale(0.0f), mAnimName(), mAnimHash(), mAnimFrame(), mAnimRate() {
        mAnimWeights[0] = 0.0f;
        mAnimWeights[1] = 0.0f;
        mAnimWeights[2] = 0.0f;
        mAnimWeights[3] = 1.0f;
    }

    void OnlinePacketPlayerData::read(krp::OnlinePacketStream& rStream) {
        rStream.read(&mFlags);
        rStream.read(&mPosition);

        JGeometry::TVec3< u16 > rotation;
        rStream.read(&rotation);
        mRotation.x = unpackRotation(rotation.x);
        mRotation.y = unpackRotation(rotation.y);
        mRotation.z = unpackRotation(rotation.z);

        rStream.read(&mScale);

        if (isOnFlag(Flag_SimpleAnim)) {
            rStream.readString(mAnimName.mData, sizeof(mAnimName.mData));
        } else {
            rStream.read(&mAnimHash);
        }

        rStream.read(&mAnimFrame);
        rStream.read(&mAnimWeights);
        rStream.read(&mAnimRate);
    }

    void OnlinePacketPlayerData::write(krp::OnlinePacketStream& rStream) {
        rStream.write(&mFlags);
        rStream.write(&mPosition);

        JGeometry::TVec3< u16 > rotation;
        rotation.x = packRotation(mRotation.x);
        rotation.y = packRotation(mRotation.y);
        rotation.z = packRotation(mRotation.z);
        rStream.write(&rotation);

        rStream.write(&mScale);

        if (isOnFlag(Flag_SimpleAnim)) {
            rStream.writeString(mAnimName.mData, sizeof(mAnimName.mData));
        } else {
            rStream.write(&mAnimHash);
        }

        rStream.write(&mAnimFrame);
        rStream.write(&mAnimWeights);
        rStream.write(&mAnimRate);
    }

    OnlinePacketPlayerStage::OnlinePacketPlayerStage() : mSceneName(), mStageName(), mScenarioNo(), mSelectedScenarioNo() {}

    void OnlinePacketPlayerStage::read(krp::OnlinePacketStream& rStream) {
        rStream.readString(mSceneName.mData, sizeof(mSceneName.mData));
        rStream.readString(mStageName.mData, sizeof(mStageName.mData));
        rStream.read(&mScenarioNo);
        rStream.read(&mSelectedScenarioNo);
    }

    void OnlinePacketPlayerStage::write(krp::OnlinePacketStream& rStream) {
        rStream.writeString(mSceneName.mData, sizeof(mSceneName.mData));
        rStream.writeString(mStageName.mData, sizeof(mStageName.mData));
        rStream.write(&mScenarioNo);
        rStream.write(&mSelectedScenarioNo);
    }
}; // namespace krp
