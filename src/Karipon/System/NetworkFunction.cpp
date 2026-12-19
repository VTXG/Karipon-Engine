#include "Karipon/System/NetworkFunction.hpp"
#include <Game/Util/Functor.hpp>
#include <Game/Util/SystemUtil.hpp>
#include <cstring>
#include <revolution/ipc.h>
#include <revolution/os.h>

/*
Special thanks to:
- https://github.com/dolphin-emu/dolphin/
- https://github.com/devkitPro/libogc
- https://github.com/jmlee337/Nintendont/
- https://github.com/ACreTeam/cf-decomp/
*/

enum {
    IOCTLV_NCD_LOCK_WIRELESS_DRIVER = 0x01,
    IOCTLV_NCD_UNLOCK_WIRELESS_DRIVER = 0x02,
    IOCTLV_NCD_GET_CONFIG = 0x03,
    IOCTLV_NCD_SET_CONFIG = 0x04,
    IOCTLV_NCD_READ_CONFIG = 0x05,
    IOCTLV_NCD_WRITE_CONFIG = 0x06,
    IOCTLV_NCD_GET_LINK_STATUS = 0x07,
    IOCTLV_NCD_GET_WIRELESS_MAC_ADDRESS = 0x08,
};

enum {
    IOCTL_NWC24_SUSPEND_SCHEDULER = 0x01,
    IOCTL_NWC24_EXEC_TRY_SUSPEND_SCHEDULER = 0x02,
    IOCTL_NWC24_EXEC_RESUME_SCHEDULER = 0x03,
    IOCTL_NWC24_KD_GET_TIME_TRIGGERS = 0x04,
    IOCTL_NWC24_SET_SCHEDULE_SPAN = 0x05,
    IOCTL_NWC24_STARTUP_SOCKET = 0x06,
    IOCTL_NWC24_CLEANUP_SOCKET = 0x07,
    IOCTL_NWC24_LOCK_SOCKET = 0x08,
    IOCTL_NWC24_UNLOCK_SOCKET = 0x09,
    IOCTL_NWC24_CHECK_MAIL_NOW = 0x0A,
    IOCTL_NWC24_SEND_MAIL_NOW = 0x0B,
    IOCTL_NWC24_RECEIVE_MAIL_NOW = 0x0C,
    IOCTL_NWC24_SAVE_MAIL_NOW = 0x0D,
    IOCTL_NWC24_DOWNLOAD_NOW_EX = 0x0E,
    IOCTL_NWC24_REQUEST_GENERATED_USER_ID = 0x0F,
    IOCTL_NWC24_REQUEST_REGISTER_USER_ID = 0x10,
    IOCTL_NWC24_GET_SCHEDULER_STAT = 0x1E,
    IOCTL_NWC24_SET_FILTER_MODE = 0x1F,
    IOCTL_NWC24_SET_DEBUG_MODE = 0x20,
    IOCTL_NWC24_KD_SET_NEXT_WAKEUP = 0x21,
    IOCTL_NWC24_SET_SCRIPT_MODE = 0x22,
    IOCTL_NWC24_REQUEST_SHUTDOWN = 0x28,
};

enum {
    IOCTL_SO_ACCEPT = 0x01,
    IOCTL_SO_BIND = 0x02,
    IOCTL_SO_CLOSE = 0x03,
    IOCTL_SO_CONNECT = 0x04,
    IOCTL_SO_FCNTL = 0x05,
    IOCTL_SO_GET_PEER_NAME = 0x06,
    IOCTL_SO_GET_SOCK_NAME = 0x07,
    IOCTL_SO_GET_SOCK_OPT = 0x08,
    IOCTL_SO_SET_SOCK_OPT = 0x09,
    IOCTL_SO_LISTEN = 0x0A,
    IOCTL_SO_POLL = 0x0B,
    IOCTLV_SO_RECV_FROM = 0x0C,
    IOCTLV_SO_SEND_TO = 0x0D,
    IOCTL_SO_SHUTDOWN = 0x0E,
    IOCTL_SO_SOCKET = 0x0F,
    IOCTL_SO_GET_HOST_ID = 0x10,
    IOCTL_SO_GET_HOST_BY_NAME = 0x11,
    IOCTL_SO_GET_HOST_BY_ADDR = 0x12,
    IOCTLV_SO_GET_NAME_INFO = 0x13,
    IOCTL_SO_GET_LAST_ERROR = 0x14,
    IOCTL_SO_INETATON = 0x15,
    IOCTL_SO_INETPTON = 0x16,
    IOCTL_SO_INETNTOP = 0x17,
    IOCTLV_SO_GET_ADDR_INFO = 0x18,
    IOCTL_SO_SOCK_AT_MARK = 0x19,
    IOCTLV_SO_STARTUP = 0x1A,
    IOCTLV_SO_CLEANUP = 0x1B,
    IOCTLV_SO_GET_INTERFACE_OPT = 0x1C,
    IOCTLV_SO_SET_INTERFACE_OPT = 0x1D,
    IOCTL_SO_SET_INTERFACE = 0x1E,
    IOCTL_SO_STARTUP = 0x1F,

    IOCTL_SO_ICMP_SOCKET = 0x30,
    IOCTLV_SO_ICMP_PING = 0x31,
    IOCTL_SO_ICMP_CANCEL = 0x32,
    IOCTL_SO_ICMP_CLOS = 0x33,
};

namespace {
    static volatile IOSFd sFd = -1;
    static krp::IPAddress sIP = 0;
    static volatile IOSError sError = krp::SO_ERR_OK;
    static volatile krp::NetworkState sState = krp::NetworkState_Uninitialized;
    static volatile bool sForceClose = false;

    bool sleepAndTestForceClose(u32 sec) {
        OSSleepTicks(OSSecondsToTicks(sec));
        return sForceClose;
    }

    void resetInternalState(krp::NetworkState state) {
        sFd = -1;
        sIP = 0;
        sError = krp::SO_ERR_OK;
        sState = state;
        sForceClose = false;
    }

    IOSError initNCD() {
        IOSFd fd = IOS_Open("/dev/net/ncd/manage", 0);
        if (fd < 0) {
            return fd;
        }

        u8 linkStatus[32] ATTRIBUTE_ALIGN(32);

        IOSIoVector iov[1] ATTRIBUTE_ALIGN(32);
        iov[0].base = linkStatus;
        iov[0].length = sizeof(linkStatus);

        IOSError err = krp::SO_ERR_TIMEDOUT;
        for (u32 i = 0; i < 20; i++) {
            err = IOS_Ioctlv(fd, IOCTLV_NCD_GET_LINK_STATUS, 0, 1, iov);
            if (err >= 0) {
                break;
            }

            if (sleepAndTestForceClose(1)) {
                err = krp::SO_ERR_CANCELED;
                break;
            }
        }

        IOS_Close(fd);
        return err;
    }

    IOSError initNWC24() {
        IOSFd fd = IOS_Open("/dev/net/kd/request", 0);
        if (fd < 0) {
            return fd;
        }

        u8 startup[32] ATTRIBUTE_ALIGN(32);

        IOSError err = IOS_Ioctl(fd, IOCTL_NWC24_STARTUP_SOCKET, nullptr, 0, startup, sizeof(startup));
        IOS_Close(fd);
        return err;
    }

    IOSFd initSock() {
        IOSFd fd = IOS_Open("/dev/net/ip/top", 0);
        if (fd < 0) {
            return fd;
        }

        IOSError err = IOS_Ioctl(fd, IOCTL_SO_STARTUP, nullptr, 0, nullptr, 0);
        if (err < 0) {
            IOS_Close(fd);
            return err;
        }

        return fd;
    }

    IOSError initLocalIP(IOSFd fd, krp::IPAddress& rIP) {
        for (u32 i = 0; i < 20; i++) {
            u32 ip = IOS_Ioctl(fd, IOCTL_SO_GET_HOST_ID, nullptr, 0, nullptr, 0);
            if (ip != 0) {
                rIP = ip;
                return krp::SO_ERR_OK;
            }

            if (sleepAndTestForceClose(1)) {
                return krp::SO_ERR_CANCELED;
            }
        }

        return krp::SO_ERR_TIMEDOUT;
    }

    void initProc() {
        IOSFd fd = -1;
        krp::IPAddress ip = 0;

        IOSError err = initNWC24();
        if (err >= 0) {
            err = initNCD();
        }

        if (err >= 0) {
            err = initSock();
        }

        if (err >= 0) {
            err = initLocalIP(fd = err, ip);
        }

        if (err < 0) {
            if (fd >= 0) {
                IOS_Close(fd);
            }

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
}; // namespace

namespace krp {
    void NetworkFunction::init(bool wait) {
        if (sState != krp::NetworkState_Uninitialized) {
            return;
        }

        resetInternalState(krp::NetworkState_Initializing);
        MR::startFunctionAsyncExecute(MR::Functor(&initProc), 10, "NetworkFunction::init");

        if (wait) {
            MR::waitForEndFunctionAsyncExecute("NetworkFunction::init");
        }
    }

    void NetworkFunction::close() {
        if (sState == krp::NetworkState_Initializing) {
            sForceClose = true;
            MR::waitForEndFunctionAsyncExecute("NetworkFunction::init");
        }

        if (sFd >= 0) {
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

    IOSFd NetworkFunction::initSocket(SOFamily domain, SOType type, u32 protocol) {
        if (sFd < 0) {
            return SO_ERR_NXIO;
        }

        struct {
            u32 domain;
            u32 type;
            u32 protocol;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.domain = domain;
        inParams.type = type;
        inParams.protocol = protocol;
        return IOS_Ioctl(sFd, IOCTL_SO_SOCKET, &inParams, sizeof(inParams), nullptr, 0);
    }

    IOSError NetworkFunction::closeSocket(IOSFd fd) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        struct {
            IOSFd fd;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.fd = fd;
        return IOS_Ioctl(sFd, IOCTL_SO_CLOSE, &inParams, sizeof(inParams), nullptr, 0);
    }

    IOSError NetworkFunction::bind(IOSFd fd, const SockAddress& rAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        struct {
            IOSFd fd;
            BOOL hasAddress;
            SockAddress address;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.fd = fd;
        inParams.hasAddress = TRUE;
        memcpy(&inParams.address, &rAddress, sizeof(inParams.address));
        return IOS_Ioctl(sFd, IOCTL_SO_BIND, &inParams, sizeof(inParams), nullptr, 0);
    }

    IOSError NetworkFunction::connect(IOSFd fd, const SockAddress& rAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        struct {
            IOSFd fd;
            BOOL hasAddress;
            SockAddress address;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.fd = fd;
        inParams.hasAddress = TRUE;
        memcpy(&inParams.address, &rAddress, sizeof(inParams.address));
        return IOS_Ioctl(sFd, IOCTL_SO_CONNECT, &inParams, sizeof(inParams), nullptr, 0);
    }

    IOSError NetworkFunction::fcntl(IOSFd fd, SOFcntlCommand cmd, SOFcntlFlags arg) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        struct {
            IOSFd fd;
            u32 cmd;
            u32 arg;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.fd = fd;
        inParams.cmd = cmd;
        inParams.arg = arg;
        return IOS_Ioctl(sFd, IOCTL_SO_FCNTL, &inParams, sizeof(inParams), nullptr, 0);
    }

    IOSError NetworkFunction::listen(IOSFd fd, u32 backlog) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        struct {
            IOSFd fd;
            u32 backlog;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.fd = fd;
        inParams.backlog = backlog;
        return IOS_Ioctl(sFd, IOCTL_SO_LISTEN, &inParams, sizeof(inParams), nullptr, 0);
    }

    IOSError NetworkFunction::accept(IOSFd fd, SockAddress& rAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        struct {
            IOSFd fd;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.fd = fd;

        struct {
            SockAddress address;
        } outParams ATTRIBUTE_ALIGN(32);

        IOSError err = IOS_Ioctl(sFd, IOCTL_SO_ACCEPT, &inParams, sizeof(inParams), &outParams, sizeof(outParams));
        if (err > 0) {
            rAddress = outParams.address;
        }

        return err;
    }

    IOSError NetworkFunction::recv(IOSFd fd, void* pBuffer, u32 size, SOMessageFlags flags, SockAddress* pAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        if (!IS_ALIGNED(pBuffer, 32)) {
            return SO_ERR_INVAL;
        }

        struct {
            IOSFd fd;
            u32 flags;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.fd = fd;
        inParams.flags = flags;

        struct {
            SockAddress address;
        } outParams ATTRIBUTE_ALIGN(32);

        IOSIoVector iov[3] ATTRIBUTE_ALIGN(32);
        iov[0].base = reinterpret_cast< u8* >(&inParams);
        iov[0].length = sizeof(inParams);
        iov[1].base = static_cast< u8* >(pBuffer);
        iov[1].length = size;
        iov[2].base = reinterpret_cast< u8* >(&outParams);
        iov[2].length = pAddress != nullptr ? sizeof(outParams) : 0;

        IOSError err = IOS_Ioctlv(sFd, IOCTLV_SO_RECV_FROM, 1, pAddress != nullptr ? 2 : 1, iov);
        if (err >= 0 && pAddress != nullptr) {
            *pAddress = outParams.address;
        }

        return err;
    }

    IOSError NetworkFunction::send(IOSFd fd, const void* pBuffer, u32 size, SOMessageFlags flags, const SockAddress* pAddress) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        if (!IS_ALIGNED(pBuffer, 32)) {
            return SO_ERR_INVAL;
        }

        struct {
            IOSFd fd;
            u32 flags;
            BOOL hasAddress;
            SockAddress address;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.fd = fd;
        inParams.flags = flags;

        if (pAddress != nullptr) {
            inParams.hasAddress = TRUE;
            inParams.address = *pAddress;
        } else {
            inParams.hasAddress = FALSE;
        }

        IOSIoVector iov[2] ATTRIBUTE_ALIGN(32);
        iov[0].base = static_cast< u8* >(const_cast< void* >(pBuffer));
        iov[0].length = size;
        iov[1].base = reinterpret_cast< u8* >(&inParams);
        iov[1].length = sizeof(inParams);
        return IOS_Ioctlv(sFd, IOCTLV_SO_SEND_TO, 2, 0, iov);
    }

    IOSError NetworkFunction::shutdown(IOSFd fd, SOShutdownMode how) {
        if (sFd < 0 || fd < 0) {
            return SO_ERR_NXIO;
        }

        struct {
            IOSFd fd;
            u32 how;
        } inParams ATTRIBUTE_ALIGN(32);

        inParams.fd = fd;
        inParams.how = how;
        return IOS_Ioctl(sFd, IOCTL_SO_SHUTDOWN, &inParams, sizeof(inParams), nullptr, 0);
    }

    const IPAddress& NetworkFunction::getLocalIP() {
        return sIP;
    }
}; // namespace krp
