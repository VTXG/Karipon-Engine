#include "Karipon/Util/MemoryUtil.hpp"
#include <Game/Util/MemoryUtil.hpp>
#include <Game/Util/SingletonHolder.hpp>
#include <JSystem/JKernel/JKRHeap.hpp>

namespace krp {
    bool isAppropriateHeapForArchive(const JKRHeap* pHeap) {
        return pHeap != static_cast< void* >(MR::getSceneHeapNapa());
    }

    void reportHeapForArchive(const char* pFilePath, const JKRHeap* pHeap) {
        if (pHeap == nullptr) {
            pHeap = JKRHeap::sCurrentHeap;
        }

        if (!isAppropriateHeapForArchive(pHeap)) {
            OSReport("File '%s' loaded into invalid heap '%s'\n", pFilePath, pHeap->mName);
        }
    }

    void memoryErrorCallback(const JKRHeap* pHeap, u32 size, int alignment) {
        const char* heapName;

        if (pHeap != nullptr && pHeap->mName != nullptr) {
            heapName = pHeap->mName;
        } else {
            heapName = "Unnamed";
        }

        OSPanic(__FILE__, __LINE__, "Failed to allocate memory in heap '%s' (size=%d, align=%d)", heapName, size, alignment);
    }

    ArenaAllocator::ArenaAllocator() : mData(), mSize(), mCapacity(), mParent(), mChild() {}

    ArenaAllocator::ArenaAllocator(krp::ArenaAllocator& rParent) : mData(), mSize(), mCapacity(), mParent(&rParent), mChild() {
        while (mParent->mChild != nullptr) {
            mParent = mParent->mChild;
        }

        mParent->mChild = this;
        mData = mParent->mData + mParent->mSize;
        mSize = 0;
        mCapacity = mParent->mCapacity - mParent->mSize;
    }

    void ArenaAllocator::init(u32 capacity, JKRHeap* pHeap) {
        if (mData != nullptr || mParent != nullptr) {
            return;
        }

        mCapacity = ALIGN_NEXT(capacity, 32);
        mData = new (pHeap, 0x20) u8[mCapacity];
    }

    void* ArenaAllocator::alloc(u32 size) {
        if (mData == nullptr || isLocked()) {
            return nullptr;
        }

        u32 newSize = ALIGN_NEXT(mSize + size, 32);
        if (newSize > mCapacity) {
            mSize = mCapacity;
            return nullptr;
        }

        void* data = mData + mSize;
        mSize = newSize;
        return data;
    }

    void ArenaAllocator::destroy() {
        if (mChild != nullptr) {
            mChild->destroy();
            mChild = nullptr;
        }

        if (mParent != nullptr) {
            mParent->mChild = nullptr;
        } else if (mData != nullptr) {
            delete[] mData;
        }

        mData = nullptr;
        mSize = 0;
        mCapacity = 0;
        mParent = nullptr;
    }
}; // namespace krp
