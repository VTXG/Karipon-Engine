#ifndef RVL_SDK_NWC24_SCHEDULE_H
#define RVL_SDK_NWC24_SCHEDULE_H
#include "revolution/types.h"
#include <cstdlib>

#include "revolution/nwc24/NWC24Types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 NWC24SuspendScheduler(void);
s32 NWC24ResumeScheduler(void);

#ifdef TARGET_KRP
NWC24Err NWC24iStartupSocket(NWC24Err* pSoErr);
NWC24Err NWC24iCleanupSocket(NWC24Err* pSoErr);

NWC24Err NWC24iLockSocket();
NWC24Err NWC24iUnlockSocket();
#endif

#ifdef __cplusplus
}
#endif
#endif
