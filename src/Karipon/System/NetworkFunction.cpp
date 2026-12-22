#include "Karipon/System/NetworkFunction.hpp"
#include "Karipon/System/NetworkInternal.hpp"
#include "Karipon/Util/MemoryUtil.hpp"
#include <Game/Util/Functor.hpp>
#include <Game/Util/MemoryUtil.hpp>
#include <Game/Util/SystemUtil.hpp>
#include <JSystem/JKernel/JKRExpHeap.hpp>
#include <cstring>
#include <revolution/ipc.h>
#include <revolution/nwc24.h>
#include <revolution/os.h>

/*
Special thanks to:
- https://github.com/dolphin-emu/dolphin/
- https://github.com/devkitPro/libogc
- https://github.com/jmlee337/Nintendont/
- https://github.com/ACreTeam/cf-decomp/
*/

namespace {
    static krp::ArenaAllocator sArena;

    static const char cInitTaskName[] = "::initNetworkTask";
    static const s32 cStartupTimeoutMs = 60000;
    static const s32 cStartupAttempts = 5;

    static volatile IOSFd sFd = -1;
    static krp::IPAddress sIP = 0;
    static volatile IOSError sError = krp::SO_ERR_OK;
    static volatile krp::NetworkState sState = krp::NetworkState_Uninitialized;
    static volatile bool sForceClose = false;

    IOSError sleepAndTestForceClose(s64 ms, OSTime timeout) {
        OSSleepTicks(OSMillisecondsToTicks(ms));

        if (OSGetTime() >= timeout) {
            return krp::SO_ERR_TIMEDOUT;
        }

        if (sForceClose) {
            return krp::SO_ERR_CANCELED;
        }

        return krp::SO_ERR_OK;
    }

    s32 convertNCDStatus(IOSError err, const s32* pLinkStatus) {
        if (err < 0) {
            return NCD_ERR_IPC;
        }

        s32 status = pLinkStatus[0];
        if (status == 0) {
            status = pLinkStatus[1];
            status = status >= 0 ? status : NCD_ERR_FATAL;
        }

        return status;
    }

    IOSError initNCD(OSTime timeout) {
        IOSFd fd = IOS_Open("/dev/net/ncd/manage", 0);
        if (fd < 0) {
            return fd;
        }

        krp::ArenaAllocator allocator(sArena);
        IOSIoVector* iov = allocator.alloc< IOSIoVector >(1);
        s32* linkStatus = allocator.alloc< s32 >(8);

        iov[0].base = reinterpret_cast< u8* >(linkStatus);
        iov[0].length = sizeof(*linkStatus) * 8;

        s32 status = NCD_LINKSTATUS_WORKING;

        while (true) {
            IOSError err = IOS_Ioctlv(fd, IOCTLV_NCD_GET_LINK_STATUS, 0, 1, iov);
            status = convertNCDStatus(err, linkStatus);
            if (status != NCD_ERR_INPROGRESS && status != NCD_LINKSTATUS_WORKING) {
                break;
            }

            err = sleepAndTestForceClose(100, timeout);
            if (err < 0) {
                IOS_Close(fd);

                if (err == krp::SO_ERR_CANCELED) {
                    return err;
                }

                if (status == NCD_LINKSTATUS_WORKING) {
                    return krp::SO_ERR_LINK_UP_TIMEOUT;
                }

                return krp::SO_ERR_FATAL;
            }
        }

        IOS_Close(fd);

        if (status < 0) {
            return krp::SO_ERR_FATAL;
        }

        if (status == NCD_LINKSTATUS_NONE) {
            return krp::SO_ERR_NOENT;
        }

        return krp::SO_ERR_OK;
    }

    IOSFd initSock() {
        return IOS_Open("/dev/net/ip/top", 0);
    }

    IOSError convertNWC24Error(s32 nwc24Err, s32 soErr) {
        s32 result = krp::SO_ERR_INVAL;
        switch (nwc24Err) {
        case NWC24_OK:
            result = krp::SO_ERR_OK;
            break;
        case NWC24_ERR_MUTEX:
        case NWC24_ERR_NOT_FOUND:
            result = krp::SO_ERR_NOLINK;
            break;
        case NWC24_ERR_CONFIG_NETWORK:
        case NWC24_ERR_FAILED:
            result = soErr;
            break;
        case NWC24_ERR_FATAL:
            result = krp::SO_ERR_FATAL;
            break;
        case NWC24_ERR_INPROGRESS:
            result = krp::SO_ERR_INPROGRESS;
            break;
        }
        return result;
    }

    IOSError initNWC24(OSTime timeout) {
        IOSError err = krp::SO_ERR_OK;
        NWC24Err soErr = NWC24_OK;
        NWC24Err nwc24Err = NWC24_OK;

        while (true) {
            nwc24Err = NWC24iStartupSocket(&soErr);
            if (nwc24Err != NWC24_ERR_INPROGRESS) {
                break;
            }

            err = sleepAndTestForceClose(100, timeout);
            if (err < 0) {
                break;
            }
        }

        if (err == krp::SO_ERR_OK) {
            err = convertNWC24Error(nwc24Err, soErr);
        }

        return err;
    }

    IOSError getInterfaceError(IOSFd fd, IOSError& rError) {
        krp::ArenaAllocator allocator(sArena);
        IOSIoVector* iov = allocator.alloc< IOSIoVector >(3);
        SOGetInterfaceOptParams* inParams = allocator.alloc< SOGetInterfaceOptParams >();
        s32* length = allocator.alloc< s32 >();
        s32* value = allocator.alloc< s32 >();

        inParams->level = krp::SO_SOL_CONFIG;
        inParams->option = krp::SO_CONFIG_ERROR;
        *length = sizeof(s32);

        iov[0].base = reinterpret_cast< u8* >(inParams);
        iov[0].length = sizeof(*inParams);
        iov[1].base = reinterpret_cast< u8* >(value);
        iov[1].length = sizeof(*value);
        iov[2].base = reinterpret_cast< u8* >(length);
        iov[2].length = sizeof(*length);

        IOSError err = IOS_Ioctlv(fd, IOCTLV_SO_GET_INTERFACE_OPT, 1, 2, iov);
        if (err < 0) {
            return err;
        }

        if (*length > sizeof(s32)) {
            return krp::SO_ERR_INVAL;
        }

        rError = *value;
        return krp::SO_ERR_OK;
    }

    IOSError initLocalIP(IOSFd fd, krp::IPAddress& localIP, OSTime timeout) {
        while (true) {
            IOSError interfaceErr = krp::SO_ERR_OK;
            IOSError err = getInterfaceError(fd, interfaceErr);
            if (err < 0) {
                return err;
            }

            if (interfaceErr != 0) {
                return interfaceErr;
            }

            u32 ip = IOS_Ioctl(fd, IOCTL_SO_GET_HOST_ID, nullptr, 0, nullptr, 0);
            if (ip != 0) {
                localIP = ip;
                return krp::SO_ERR_OK;
            }

            err = sleepAndTestForceClose(100, timeout);
            if (err < 0) {
                return err;
            }
        }
    }

    IOSError initNetwork(IOSFd& rFd, krp::IPAddress& localIP, OSTime timeout) {
        IOSError err = initNCD(timeout);
        if (err < 0) {
            return err;
        }

        IOSFd fd = initSock();
        if (fd < 0) {
            return fd;
        }

        err = initNWC24(timeout);
        if (err < 0) {
            IOS_Close(fd);
            return err;
        }

        err = initLocalIP(fd, localIP, timeout);
        if (err < 0) {
            NWC24iCleanupSocket(nullptr);
            IOS_Close(fd);
            return err;
        }

        rFd = fd;
        return krp::SO_ERR_OK;
    }

    void initNetworkTask() {
        IOSFd fd = -1;
        krp::IPAddress ip = 0;

        OSTime timeout = OSGetTime() + OSMillisecondsToTicks(cStartupTimeoutMs);
        IOSError err = krp::SO_ERR_OK;

        for (u32 i = 0; i < cStartupAttempts; i++) {
            err = initNetwork(fd, ip, timeout);
            if (err != krp::SO_ERR_RETRY_STARTUP) {
                break;
            }
        }

        if (err < 0) {
            sFd = -1;
            sIP = 0;
            sError = err;
            sState = krp::NetworkState_Uninitialized;
        } else {
            sFd = fd;
            sIP = ip;
            sError = err;
            sState = krp::NetworkState_Initialized;
        }

        sForceClose = false;
    }

    void resetInternalState(krp::NetworkState state) {
        sFd = -1;
        sIP = 0;
        sError = krp::SO_ERR_OK;
        sState = state;
        sForceClose = false;
    }
}; // namespace

namespace krp {
    void NetworkFunction::setup() {
        sArena.init(256, MR::getStationedHeapGDDR3());
    }

    void NetworkFunction::initSystem(bool wait) {
        if (sState != krp::NetworkState_Uninitialized) {
            return;
        }

        resetInternalState(krp::NetworkState_Initializing);
        MR::startFunctionAsyncExecute(MR::Functor(&initNetworkTask), 10, cInitTaskName);

        if (wait) {
            MR::waitForEndFunctionAsyncExecute(cInitTaskName);
        }
    }

    void NetworkFunction::closeSystem() {
        if (sState == krp::NetworkState_Initializing) {
            sForceClose = true;
            MR::waitForEndFunctionAsyncExecute(cInitTaskName);
        }

        if (sFd >= 0) {
            NWC24iCleanupSocket(nullptr);
            IOS_Close(sFd);
        }

        resetInternalState(krp::NetworkState_Uninitialized);
    }

    IOSError NetworkFunction::getError() {
        return sError;
    }

    NetworkState NetworkFunction::getState() {
        return sState;
    }

    IOSFd NetworkFunction::socket(krp::SOFamily domain, krp::SOType type, u32 protocol) {
        if (sFd < 0) {
            return SO_ERR_NXIO;
        }

        krp::ArenaAllocator allocator(sArena);
        SOSocketParams* params = allocator.alloc< SOSocketParams >();

        params->domain = domain;
        params->type = type;
        params->protocol = protocol;

        return IOS_Ioctl(sFd, IOCTL_SO_SOCKET, params, sizeof(*params), nullptr, 0);
    }

    IOSError NetworkFunction::close(IOSFd fd) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        krp::ArenaAllocator allocator(sArena);
        SOFdParams* params = allocator.alloc< SOFdParams >();

        params->fd = fd;

        return IOS_Ioctl(sFd, IOCTL_SO_CLOSE, params, sizeof(*params), nullptr, 0);
    }

    IOSError NetworkFunction::bind(IOSFd fd, const krp::SockAddress& rAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        if (!rAddress.isValid() || rAddress.mPort == 0) {
            return krp::SO_ERR_INVAL;
        }

        krp::ArenaAllocator allocator(sArena);
        SOAddressParams* params = allocator.alloc< SOAddressParams >();

        params->fd = fd;
        params->hasAddress = TRUE;
        memcpy(params->address, &rAddress, sizeof(rAddress));

        return IOS_Ioctl(sFd, IOCTL_SO_BIND, params, sizeof(*params), nullptr, 0);
    }

    IOSError NetworkFunction::connect(IOSFd fd, const krp::SockAddress& rAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        if (!rAddress.isValid() || rAddress.mPort == 0) {
            return krp::SO_ERR_INVAL;
        }

        krp::ArenaAllocator allocator(sArena);
        SOAddressParams* params = allocator.alloc< SOAddressParams >();

        params->fd = fd;
        params->hasAddress = TRUE;
        memcpy(params->address, &rAddress, sizeof(rAddress));

        return IOS_Ioctl(sFd, IOCTL_SO_CONNECT, params, sizeof(*params), nullptr, 0);
    }

    IOSError NetworkFunction::fcntl(IOSFd fd, krp::SOFcntlCommand cmd, krp::SOFcntlFlags arg) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        krp::ArenaAllocator allocator(sArena);
        SOFcntlParams* params = allocator.alloc< SOFcntlParams >();

        params->fd = fd;
        params->cmd = cmd;
        params->arg = arg;

        return IOS_Ioctl(sFd, IOCTL_SO_FCNTL, params, sizeof(*params), nullptr, 0);
    }

    IOSError NetworkFunction::listen(IOSFd fd, u32 backlog) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        krp::ArenaAllocator allocator(sArena);
        SOListenParams* params = allocator.alloc< SOListenParams >();

        params->fd = fd;
        params->backlog = backlog;

        return IOS_Ioctl(sFd, IOCTL_SO_LISTEN, params, sizeof(*params), nullptr, 0);
    }

    IOSError NetworkFunction::accept(IOSFd fd, krp::SockAddress& rAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        krp::ArenaAllocator allocator(sArena);
        SOFdParams* inParams = allocator.alloc< SOFdParams >();
        krp::SockAddress* outParams = allocator.alloc< krp::SockAddress >();

        inParams->fd = fd;

        *outParams = krp::SockAddress();

        IOSError err = IOS_Ioctl(sFd, IOCTL_SO_ACCEPT, inParams, sizeof(*inParams), outParams, sizeof(*outParams));
        if (err >= 0) {
            rAddress = *outParams;
        }

        return err;
    }

    IOSError NetworkFunction::getSockName(IOSFd fd, krp::SockAddress& rAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        krp::ArenaAllocator allocator(sArena);
        SOFdParams* inParams = allocator.alloc< SOFdParams >();
        krp::SockAddress* outParams = allocator.alloc< krp::SockAddress >();

        inParams->fd = fd;

        *outParams = krp::SockAddress();

        IOSError err = IOS_Ioctl(sFd, IOCTL_SO_GET_SOCK_NAME, inParams, sizeof(*inParams), outParams, sizeof(*outParams));
        if (err >= 0) {
            rAddress = *outParams;
        }

        return err;
    }

    IOSError NetworkFunction::getSockOpt(IOSFd fd, krp::SOOptionLevel level, krp::SOOptionFlags option, void* pValue, u32* pSize) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        krp::ArenaAllocator allocator(sArena);
        SOGetSockOptParams* outParams = allocator.alloc< SOGetSockOptParams >();

        outParams->fd = fd;
        outParams->level = level;
        outParams->option = option;

        IOSError err = IOS_Ioctl(sFd, IOCTL_SO_GET_SOCK_OPT, nullptr, 0, outParams, sizeof(*outParams));
        if (err >= 0 && pSize != nullptr) {
            u32 length = outParams->length;
            if (length > sizeof(outParams->value)) {
                return SO_ERR_INVAL;
            }

            if (*pSize >= length && pValue != nullptr) {
                memcpy(pValue, outParams->value, length);
            } else {
                err = SO_ERR_INVAL;
            }

            *pSize = length;
        }

        return err;
    }

    IOSError NetworkFunction::setSockOpt(IOSFd fd, krp::SOOptionLevel level, krp::SOOptionFlags option, const void* pValue, u32 size) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        if (size > 20) {
            return SO_ERR_INVAL;
        }

        krp::ArenaAllocator allocator(sArena);
        SOSetSockOptParams* inParams = allocator.alloc< SOSetSockOptParams >();

        inParams->fd = fd;
        inParams->level = level;
        inParams->option = option;
        inParams->length = size;

        if (pValue != nullptr) {
            memcpy(inParams->value, pValue, size);
        }

        return IOS_Ioctl(sFd, IOCTL_SO_SET_SOCK_OPT, inParams, sizeof(*inParams), nullptr, 0);
    }

    IOSError NetworkFunction::recv(IOSFd fd, void* pBuffer, u32 size, krp::SOMessageFlags flags, krp::SockAddress* pAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        if (size > 0 && pBuffer == nullptr) {
            return SO_ERR_INVAL;
        }

        if (size > 0x8000 || !IS_ALIGNED(pBuffer, 32)) {
            return SO_ERR_INVAL;
        }

        krp::ArenaAllocator allocator(sArena);
        IOSIoVector* iov = allocator.alloc< IOSIoVector >(3);
        SORecvParams* inParams = allocator.alloc< SORecvParams >();
        krp::SockAddress* outParams = allocator.alloc< krp::SockAddress >();

        inParams->fd = fd;
        inParams->flags = flags;

        *outParams = krp::SockAddress();

        iov[0].base = reinterpret_cast< u8* >(inParams);
        iov[0].length = sizeof(*inParams);
        iov[1].base = static_cast< u8* >(pBuffer);
        iov[1].length = size;

        if (pAddress != nullptr) {
            iov[2].base = reinterpret_cast< u8* >(outParams);
            iov[2].length = sizeof(*outParams);
        } else {
            iov[2].base = nullptr;
            iov[2].length = 0;
        }

        IOSError err = IOS_Ioctlv(sFd, IOCTLV_SO_RECV_FROM, 1, 2, iov);

        if (err >= 0 && pAddress != nullptr) {
            *pAddress = *outParams;
        }

        return err;
    }

    IOSError NetworkFunction::send(IOSFd fd, const void* pBuffer, u32 size, krp::SOMessageFlags flags, const krp::SockAddress* pAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        if (size > 0 && pBuffer == nullptr) {
            return SO_ERR_INVAL;
        }

        if (size > 0x8000 || !IS_ALIGNED(pBuffer, 32)) {
            return SO_ERR_INVAL;
        }

        if (pAddress != nullptr && !pAddress->isValid()) {
            return SO_ERR_INVAL;
        }

        krp::ArenaAllocator allocator(sArena);
        IOSIoVector* iov = allocator.alloc< IOSIoVector >(2);
        SOSendParams* inParams = allocator.alloc< SOSendParams >();

        inParams->fd = fd;
        inParams->flags = flags;

        if (pAddress != nullptr) {
            inParams->hasAddress = TRUE;
            memcpy(inParams->address, pAddress, sizeof(*pAddress));
        } else {
            inParams->hasAddress = FALSE;
        }

        iov[0].base = static_cast< u8* >(const_cast< void* >(pBuffer));
        iov[0].length = size;
        iov[1].base = reinterpret_cast< u8* >(inParams);
        iov[1].length = sizeof(*inParams);

        return IOS_Ioctlv(sFd, IOCTLV_SO_SEND_TO, 2, 0, iov);
    }

    IOSError NetworkFunction::poll(krp::SockPoll* pPolls, u32 count, s64 timeout) {
        if (sFd < 0) {
            return SO_ERR_NXIO;
        }

        if (pPolls == nullptr) {
            return SO_ERR_INVAL;
        }

        krp::ArenaAllocator allocator(sArena);
        krp::SockPoll* outPolls = allocator.alloc< krp::SockPoll >(count);
        s64* inTimeout = allocator.alloc< s64 >();

        *inTimeout = timeout < 0 ? -1 : timeout;

        u32 pollSize = count * sizeof(*outPolls);
        memcpy(outPolls, pPolls, pollSize);

        IOSError err = IOS_Ioctl(sFd, IOCTL_SO_POLL, inTimeout, sizeof(*inTimeout), outPolls, pollSize);
        if (err >= 0) {
            memcpy(pPolls, outPolls, pollSize);
        }

        return err;
    }

    IOSError NetworkFunction::shutdown(IOSFd fd, krp::SOShutdownMode how) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        krp::ArenaAllocator allocator(sArena);
        SOShutdownParams* inParams = allocator.alloc< SOShutdownParams >();

        inParams->fd = fd;
        inParams->how = how;

        return IOS_Ioctl(sFd, IOCTL_SO_SHUTDOWN, inParams, sizeof(*inParams), nullptr, 0);
    }

    const IPAddress& NetworkFunction::getLocalIP() {
        return sIP;
    }
}; // namespace krp
