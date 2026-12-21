#pragma once

#include <revolution/types.h>

class JKRHeap;

namespace krp {
    bool isAppropriateHeapForArchive(const JKRHeap* pHeap);
    void reportHeapForArchive(const char* pFilePath, const JKRHeap* pHeap);
    void memoryErrorCallback(const JKRHeap* pHeap, u32 size, int alignment);

    class ArenaAllocator {
    public:
        ArenaAllocator();
        ArenaAllocator(krp::ArenaAllocator& rParent);

        ~ArenaAllocator() {
            destroy();
        }

        void init(u32 capacity, JKRHeap* pHeap);
        void* alloc(u32 size);

        template < typename T >
        T* alloc(u32 count = 1) {
            return static_cast< T* >(alloc(sizeof(T) * count));
        }

        bool isLocked() const {
            return mChild != nullptr;
        }

    private:
        // these are not defined on purpose
        ArenaAllocator(const krp::ArenaAllocator&);
        ArenaAllocator& operator=(const krp::ArenaAllocator&);

        void destroy();

        u8* mData;
        u32 mSize;
        u32 mCapacity;
        krp::ArenaAllocator* mParent;
        krp::ArenaAllocator* mChild;
    };
}; // namespace krp
