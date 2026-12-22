#pragma once

#include "Karipon/Globals.hpp"
#include <JSystem/JKernel/JKRHeap.hpp>
#include <revolution/ipc.h>
#include <revolution/types.h>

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
    NCD_LINKSTATUS_WORKING = 1,
    NCD_LINKSTATUS_NONE = 2,
};

enum {
    NCD_ERR_NONE = 0,
    NCD_ERR_FATAL = -1,
    NCD_ERR_IPC = -2,
    NCD_ERR_INPROGRESS = -8,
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

struct SOSocketParams {
    /* 0x0 */ u32 domain;
    /* 0x4 */ u32 type;
    /* 0x8 */ u32 protocol;
};

KRP_ASSERT(sizeof(SOSocketParams) == 12);

struct SOFdParams {
    /* 0x0 */ IOSFd fd;
};

KRP_ASSERT(sizeof(SOFdParams) == 4);

struct SOListenParams {
    /* 0x0 */ IOSFd fd;
    /* 0x4 */ u32 backlog;
};

KRP_ASSERT(sizeof(SOListenParams) == 8);

struct SOFcntlParams {
    /* 0x0 */ IOSFd fd;
    /* 0x4 */ u32 cmd;
    /* 0x8 */ u32 arg;
};

KRP_ASSERT(sizeof(SOFcntlParams) == 12);

struct SOShutdownParams {
    /* 0x0 */ IOSFd fd;
    /* 0x4 */ u32 how;
};

KRP_ASSERT(sizeof(SOShutdownParams) == 8);

struct SOAddressParams {
    /* 0x0 */ IOSFd fd;
    /* 0x4 */ BOOL hasAddress;
    /* 0x8 */ u8 address[28];
};

KRP_ASSERT(sizeof(SOAddressParams) == 36);

struct SORecvParams {
    /* 0x0 */ IOSFd fd;
    /* 0x4 */ u32 flags;
};

KRP_ASSERT(sizeof(SORecvParams) == 8);

struct SOSendParams {
    /* 0x0 */ IOSFd fd;
    /* 0x4 */ u32 flags;
    /* 0x8 */ BOOL hasAddress;
    /* 0xC */ u8 address[28];
};

KRP_ASSERT(sizeof(SOSendParams) == 40);

struct SOGetSockOptParams {
    /* 0x00 */ IOSFd fd;
    /* 0x04 */ u32 level;
    /* 0x08 */ u32 option;
    /* 0x0C */ u32 length;
    /* 0x10 */ u8 value[8];
};

KRP_ASSERT(sizeof(SOGetSockOptParams) == 24);

struct SOSetSockOptParams {
    /* 0x00 */ IOSFd fd;
    /* 0x04 */ u32 level;
    /* 0x08 */ u32 option;
    /* 0x0C */ u32 length;
    /* 0x10 */ u8 value[20];
};

KRP_ASSERT(sizeof(SOSetSockOptParams) == 36);

struct SOGetInterfaceOptParams {
    /* 0x0 */ u32 level;
    /* 0x4 */ u32 option;
};

KRP_ASSERT(sizeof(SOGetInterfaceOptParams) == 8);
