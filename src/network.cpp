#include "network.h"
#include "config.h"

#if MULTIPLAYER_READY == 1
#include <esp_now.h>
#include <WiFi.h>
#include <Arduino.h>

static NetState _state     = NET_DISCONNECTED;
static NetRole  _role      = ROLE_UNDECIDED;
static uint8_t  _peerMAC[6] = {0};
static bool     _peerKnown  = false;
static uint8_t  _txSeq      = 0;

#define RX_BUF 4
static NetPacket _rxBuf[RX_BUF];
static uint8_t   _rxHead=0,_rxTail=0,_rxCount=0;
static unsigned long _lastRx=0,_lastTx=0;
#define PING_MS   500
#define TIMEOUT_MS 2000

static void IRAM_ATTR _onRecv(const uint8_t* mac,const uint8_t* data,int len){
    if(len<(int)sizeof(NetPacket))return;
    NetPacket p; memcpy(&p,data,sizeof(p));
    if(!_peerKnown){memcpy(_peerMAC,mac,6);_peerKnown=true;}
    if(_rxCount<RX_BUF){_rxBuf[_rxHead]=p;_rxHead=(_rxHead+1)%RX_BUF;_rxCount++;}
    _lastRx=millis();
}
static void IRAM_ATTR _onSent(const uint8_t*,esp_now_send_status_t){}

static void _registerPeer(){
    esp_now_peer_info_t p={};
    memcpy(p.peer_addr,_peerMAC,6);p.channel=1;p.encrypt=false;
    if(!esp_now_is_peer_exist(_peerMAC))esp_now_add_peer(&p);
}
static void _sendPing(){
    if(!_peerKnown)return;
    NetPacket p={};p.type=PKT_PING;p.seq=_txSeq++;p.role=(uint8_t)_role;
    esp_now_send(_peerMAC,(uint8_t*)&p,sizeof(p));_lastTx=millis();
}
static void _negotiateRole(){
    uint8_t my[6];WiFi.macAddress(my);
    _role=(memcmp(my,_peerMAC,6)<0)?ROLE_HOST:ROLE_CLIENT;
}

void net_init(){
    WiFi.mode(WIFI_STA);WiFi.disconnect();
    if(esp_now_init()!=ESP_OK)return;
    esp_now_register_recv_cb(_onRecv);
    esp_now_register_send_cb(_onSent);
    _state=NET_SEARCHING;
}
void net_update(){
    unsigned long now=millis();
    if(_state==NET_SEARCHING&&_peerKnown){_registerPeer();_negotiateRole();_state=NET_PAIRED;}
    static uint8_t ok=0;
    if(_state==NET_PAIRED&&now-_lastTx>PING_MS){
        _sendPing();
        if(now-_lastRx<PING_MS*2){ok++;if(ok>=3)_state=NET_READY;}
    }
    if(_state>=NET_PAIRED&&now-_lastRx>TIMEOUT_MS){
        _state=NET_SEARCHING;_peerKnown=false;ok=0;
    }
}
NetState net_getState(){ return _state; }
NetRole  net_getRole() { return _role; }
bool net_sendPacket(const NetPacket* p){
    if(!_peerKnown)return false;
    NetPacket pk=*p;pk.seq=_txSeq++;
    return esp_now_send(_peerMAC,(uint8_t*)&pk,sizeof(pk))==ESP_OK;
}
bool net_receivePacket(NetPacket* out){
    if(!_rxCount)return false;
    *out=_rxBuf[_rxTail];_rxTail=(_rxTail+1)%RX_BUF;_rxCount--;return true;
}
void net_printStatus(){
    Serial.printf("[net] State=%d Role=%d Peer=%d\n",_state,_role,_peerKnown);
}
#endif
