#pragma once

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
        SO_MSG_NONBLOCK = 0x4, // TODO: investigate if this flag actually does something on real hardware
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

    enum SOReturnCode {
        SO_ERR_OK = 0,
        SO_ERR_2BIG = -1,
        SO_ERR_ACCES = -2,
        SO_ERR_ADDRINUSE = -3,
        SO_ERR_ADDRNOTAVAIL = -4,
        SO_ERR_AFNOSUPPORT = -5,
        SO_ERR_AGAIN = -6,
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
    };

    struct MACAddress {
        /* 0x00 */ u8 mOctets[6];
    };

    struct IPAddress {
        IPAddress() : mAddress() {}
        IPAddress(u32 address) : mAddress(address) {}

        bool operator==(const IPAddress& rOther) const {
            return mAddress == rOther.mAddress;
        }

        bool operator!=(const IPAddress& rOther) const {
            return !(*this == rOther);
        }

        union {
            /* 0x00 */ u32 mAddress;
            /* 0x00 */ u8 mOctets[4];
        };
    };

    struct SockAddress {
        SockAddress() : mLength(sizeof(SockAddress)), mFamily(SO_AF_INET), mPort(), mIP() {}

        bool operator==(const SockAddress& rOther) const {
            return mIP == rOther.mIP && mPort == rOther.mPort;
        }

        bool operator!=(const SockAddress& rOther) const {
            return !(*this == rOther);
        }

        /* 0x00 */ u8 mLength;
        /* 0x01 */ u8 mFamily;
        /* 0x02 */ u16 mPort;
        /* 0x04 */ IPAddress mIP;
    };

    enum NetworkState {
        NetworkState_Uninitialized,
        NetworkState_Initializing,
        NetworkState_Initialized,
    };

    class NetworkFunction {
    public:        
        static void init(bool wait = false);
        static void close();
        static IOSError getError();
        static NetworkState getState();

        static IOSFd initSocket(SOFamily domain, SOType type, u32 protocol);
        static IOSError closeSocket(IOSFd fd);
        static IOSError bind(IOSFd fd, const SockAddress& rAddress);
        static IOSError connect(IOSFd fd, const SockAddress& rAddress);
        static IOSError fcntl(IOSFd fd, SOFcntlCommand cmd, SOFcntlFlags arg);
        static IOSError listen(IOSFd fd, u32 backlog);
        static IOSError accept(IOSFd fd, SockAddress& rAddress);
        static IOSError recv(IOSFd fd, void* pBuffer, u32 size, SOMessageFlags flags, SockAddress* pAddress = nullptr);
        static IOSError send(IOSFd fd, const void* pBuffer, u32 size, SOMessageFlags flags, const SockAddress* pAddress = nullptr);
        static IOSError shutdown(IOSFd fd, SOShutdownMode how);
        static const IPAddress& getLocalIP();
    };
}; // namespace krp
