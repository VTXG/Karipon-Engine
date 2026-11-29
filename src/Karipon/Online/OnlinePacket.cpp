#include "Karipon/Online/OnlinePacket.hpp"
#include <cstring>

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
    }

    void OnlinePacketStream::write(const void* pBuffer, u32 size) {
        if (size == 0) {
            return;
        }

        u32 newPosition = mPosition + size;
        if (newPosition > mCapacity) {
            mPosition = mSize;
            mIsError = true;
            return;
        }

        memcpy(mData + mPosition, pBuffer, size);

        if (mSize < newPosition) {
            mSize = newPosition;
        }
    }

    void OnlinePacketHeader::read(OnlinePacketStream& rStream) {
        rStream.read(&mTimestamp);
        rStream.read(&mSize);
        rStream.read(&mType);
        rStream.read(&mPlayerID);
    }

    void OnlinePacketHeader::write(OnlinePacketStream& rStream) {
        rStream.write(&mTimestamp);
        rStream.write(&mSize);
        rStream.write(&mType);
        rStream.write(&mPlayerID);
    }
}; // namespace krp
