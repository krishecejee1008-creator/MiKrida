#pragma once
#include <Arduino.h>
#include <stdint.h>
#include "config.h"

#define PKT_PING     0x01
#define PKT_INPUT    0x02
#define PKT_STATE    0x03
#define PKT_READY    0x04
#define PKT_GAMEOVER 0x05

typedef enum { ROLE_UNDECIDED=0, ROLE_HOST, ROLE_CLIENT } NetRole;
typedef enum { NET_DISCONNECTED=0, NET_SEARCHING, NET_PAIRED, NET_READY } NetState;

struct __attribute__((packed)) NetPacket {
    uint8_t  type;
    uint8_t  seq;
    uint8_t  buttons;
    uint8_t  role;
    uint16_t score;
    uint8_t  data[4];
};

#if MULTIPLAYER_READY == 0
inline void     net_init()                       {}
inline void     net_update()                     {}
inline NetState net_getState()                   { return NET_DISCONNECTED; }
inline NetRole  net_getRole()                    { return ROLE_UNDECIDED; }
inline bool     net_sendPacket(const NetPacket*) { return false; }
inline bool     net_receivePacket(NetPacket*)    { return false; }
inline void     net_printStatus()                { Serial.println("Coming soon"); }
#else
void     net_init();
void     net_update();
NetState net_getState();
NetRole  net_getRole();
bool     net_sendPacket(const NetPacket* pkt);
bool     net_receivePacket(NetPacket* out);
void     net_printStatus();
#endif
