#pragma once

#include "Karipon/Globals.hpp"
#include <private/iostypes.h>
#include <revolution/types.h>

namespace krp {
    enum SOFamily {
        SO_AF_INET = 2,
    };

    enum SOType {
        SO_SOCK_STREAM = 1,
        SO_SOCK_DGRAM = 2,
    };

    enum SOMessageFlags {
        SO_MSG_NONE = 0,
        SO_MSG_OOB = 0x1,
        SO_MSG_PEEK = 0x2,
    };

    enum SOFcntlCommand {
        SO_F_GETFL = 3,
        SO_F_SETFL = 4,
    };

    enum SOFcntlFlags {
        SO_O_NONE = 0,
        SO_O_NONBLOCK = 0x4,
    };

    enum SOShutdownMode {
        SO_SHUT_RD = 0,
        SO_SHUT_WR = 1,
        SO_SHUT_RDWR = 2,
    };

    enum SOOptionLevel {
        SO_SOL_IP = 0,
        SO_SOL_ICMP = 1,
        SO_SOL_TCP = 6,
        SO_SOL_UDP = 17,
        SO_SOL_CONFIG = 0xFFFE,
        SO_SOL_SOCKET = 0xFFFF,
    };

    enum SOOptionConfig {
        SO_CONFIG_FILTER_INPUT = 0x1001,
        SO_CONFIG_FILTER_OUTPUT = 0x1002,
        SO_CONFIG_ERROR = 0x1003,
        SO_CONFIG_MAC_ADDRESS = 0x1004,
        SO_CONFIG_LINK_STATE = 0x1005,
        SO_CONFIG_INTERFACE_STATISTICS = 0x1006,
        SO_CONFIG_MUTE = 0x1007,
    };

    enum SOOptionFlags {
        SO_OPT_REUSEADDR = 0x4,
        SO_OPT_KEEPALIVE = 0x8,
        SO_OPT_BROADCAST = 0x9,
        SO_OPT_LINGER = 0x80,
        SO_OPT_OOBINLINE = 0x100,
        SO_OPT_SNDBUFF = 0x1001,
        SO_OPT_RCVBUFF = 0x1002,
        SO_OPT_SNDLOWAT = 0x1003,
        SO_OPT_RCVLOWAT = 0x1004,
        SO_OPT_TYPE = 0x1008,
        SO_OPT_ERROR = 0x1009,
    };

    enum SOPollEvents {
        SO_POLLRDNORM = 0x1,
        SO_POLLRDBAND = 0x2,
        SO_POLLPRI = 0x4,
        SO_POLLWRNORM = 0x8,
        SO_POLLWRBAND = 0x10,
        SO_POLLERR = 0x20,
        SO_POLLHUP = 0x40,
        SO_POLLNVAL = 0x80,
        SO_POLLIN = SO_POLLRDNORM | SO_POLLRDBAND,
        SO_POLLOUT = SO_POLLWRNORM,
    };

    enum SOReturnCode {
        SO_ERR_OK = 0,
        SO_ERR_2BIG = -1,
        SO_ERR_ACCES = -2,
        SO_ERR_ADDRINUSE = -3,
        SO_ERR_ADDRNOTAVAIL = -4,
        SO_ERR_AFNOSUPPORT = -5,
        SO_ERR_AGAIN = -6,
        SO_ERR_WOULDBLOCK = SO_ERR_AGAIN,
        SO_ERR_ALREADY = -7,
        SO_ERR_BADF = -8,
        SO_ERR_BADMSG = -9,
        SO_ERR_BUSY = -10,
        SO_ERR_CANCELED = -11,
        SO_ERR_CHILD = -12,
        SO_ERR_CONNABORTED = -13,
        SO_ERR_CONNREFUSED = -14,
        SO_ERR_CONNRESET = -15,
        SO_ERR_DEADLK = -16,
        SO_ERR_DESTADDRREQ = -17,
        SO_ERR_DOM = -18,
        SO_ERR_DQUOT = -19,
        SO_ERR_EXIST = -20,
        SO_ERR_FAULT = -21,
        SO_ERR_FBIG = -22,
        SO_ERR_HOSTUNREACH = -23,
        SO_ERR_IDRM = -24,
        SO_ERR_ILSEQ = -25,
        SO_ERR_INPROGRESS = -26,
        SO_ERR_INTR = -27,
        SO_ERR_INVAL = -28,
        SO_ERR_IO = -29,
        SO_ERR_ISCONN = -30,
        SO_ERR_ISDIR = -31,
        SO_ERR_LOOP = -32,
        SO_ERR_MFILE = -33,
        SO_ERR_MLINK = -34,
        SO_ERR_MSGSIZE = -35,
        SO_ERR_MULTIHOP = -36,
        SO_ERR_NAMETOOLONG = -37,
        SO_ERR_NETDOWN = -38,
        SO_ERR_NETRESET = -39,
        SO_ERR_NETUNREACH = -40,
        SO_ERR_NFILE = -41,
        SO_ERR_NOBUFS = -42,
        SO_ERR_NODATA = -43,
        SO_ERR_NODEV = -44,
        SO_ERR_NOENT = -45,
        SO_ERR_NOEXEC = -46,
        SO_ERR_NOLCK = -47,
        SO_ERR_NOLINK = -48,
        SO_ERR_NOMEM = -49,
        SO_ERR_NOMSG = -50,
        SO_ERR_NOPROTOOPT = -51,
        SO_ERR_NOSPC = -52,
        SO_ERR_NOSR = -53,
        SO_ERR_NOSTR = -54,
        SO_ERR_NOSYS = -55,
        SO_ERR_NOTCONN = -56,
        SO_ERR_NOTDIR = -57,
        SO_ERR_NOTEMPTY = -58,
        SO_ERR_NOTSOCK = -59,
        SO_ERR_NOTSUP = -60,
        SO_ERR_NOTTY = -61,
        SO_ERR_NXIO = -62,
        SO_ERR_OPNOTSUPP = -63,
        SO_ERR_OVERFLOW = -64,
        SO_ERR_PERM = -65,
        SO_ERR_PIPE = -66,
        SO_ERR_PROTO = -67,
        SO_ERR_PROTONOSUPPORT = -68,
        SO_ERR_PROTOTYPE = -69,
        SO_ERR_RANGE = -70,
        SO_ERR_ROFS = -71,
        SO_ERR_SPIPE = -72,
        SO_ERR_SRCH = -73,
        SO_ERR_STALE = -74,
        SO_ERR_TIME = -75,
        SO_ERR_TIMEDOUT = -76,
        SO_ERR_TXTBSY = -77,
        SO_ERR_XDEV = -78,

        SO_ERR_RETRY_STARTUP = -112,
        SO_ERR_LINK_UP_TIMEOUT = -121,
        SO_ERR_FATAL = static_cast< int >(0x80000000),
    };

    struct IPAddress {
        IPAddress() : mAddress() {}
        IPAddress(u32 address) : mAddress(address) {}

        bool operator==(const krp::IPAddress& rOther) const {
            return mAddress == rOther.mAddress;
        }

        bool operator!=(const krp::IPAddress& rOther) const {
            return !(*this == rOther);
        }

        union {
            /* 0x0 */ u32 mAddress;
            /* 0x0 */ u8 mOctets[4];
        };
    };

    KRP_ASSERT(sizeof(krp::IPAddress) == 4);

    struct SockAddress {
        SockAddress() : mLength(sizeof(krp::SockAddress)), mFamily(SO_AF_INET), mPort(), mIP() {}

        bool isValid() const {
            return mLength == sizeof(krp::SockAddress);
        }

        bool operator==(const krp::SockAddress& rOther) const {
            return mIP == rOther.mIP && mPort == rOther.mPort;
        }

        bool operator!=(const krp::SockAddress& rOther) const {
            return !(*this == rOther);
        }

        /* 0x0 */ u8 mLength;
        /* 0x1 */ u8 mFamily;
        /* 0x2 */ u16 mPort;
        /* 0x4 */ IPAddress mIP;
    };

    KRP_ASSERT(sizeof(krp::SockAddress) == 8);

    struct SockPoll {
        /* 0x0 */ IOSFd mFd;
        /* 0x4 */ u32 mEvents;
        /* 0x8 */ u32 mRevents;
    };

    KRP_ASSERT(sizeof(krp::SockPoll) == 12);

    enum NetworkState {
        NetworkState_Uninitialized,
        NetworkState_Initializing,
        NetworkState_Initialized,
    };

    class NetworkFunction {
    public:
        static void setup();
        static void initSystem(bool wait = false);
        static void closeSystem();
        static IOSError getError();
        static NetworkState getState();

        static IOSFd socket(krp::SOFamily domain, krp::SOType type, u32 protocol);
        static IOSError close(IOSFd fd);
        static IOSError bind(IOSFd fd, const krp::SockAddress& rAddress);
        static IOSError connect(IOSFd fd, const krp::SockAddress& rAddress);
        static IOSError fcntl(IOSFd fd, SOFcntlCommand cmd, krp::SOFcntlFlags arg);
        static IOSError listen(IOSFd fd, u32 backlog);
        static IOSError accept(IOSFd fd, krp::SockAddress& rAddress);
        static IOSError getSockName(IOSFd fd, krp::SockAddress& rAddress);
        static IOSError getSockOpt(IOSFd fd, krp::SOOptionLevel level, krp::SOOptionFlags option, void* pValue, u32* pSize);
        static IOSError setSockOpt(IOSFd fd, krp::SOOptionLevel level, krp::SOOptionFlags option, const void* pValue, u32 size);
        static IOSError recv(IOSFd fd, void* pBuffer, u32 size, krp::SOMessageFlags flags = SO_MSG_NONE, krp::SockAddress* pAddress = nullptr);
        static IOSError send(IOSFd fd, const void* pBuffer, u32 size, krp::SOMessageFlags flags = SO_MSG_NONE, const krp::SockAddress* pAddress = nullptr);
        static IOSError poll(krp::SockPoll* pPolls, u32 count, s64 timeout);
        static IOSError shutdown(IOSFd fd, krp::SOShutdownMode how);
        static const IPAddress& getLocalIP();
    };
}; // namespace krp
