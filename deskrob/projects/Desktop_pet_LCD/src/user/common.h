#ifndef __COMMOON_H__
#define __COMMOON_H__

#include "stdint.h"

#ifndef NULL
#define NULL (void*)0
#endif

typedef struct{
    void (*init)(void);
    void (*deinit)(void);
    void (*write)(const uint8_t* data,uint16_t len);
    uint16_t (*read)(uint16_t cmd,uint8_t* data,uint16_t len);
    void (*procMsg)(int msgtype,int p1,int p2);
}S_DEV;

typedef struct{
    void (*init)(void);
    void (*deinit)(void);
    void (*apploop)();
}S_APP;

#define SD_CARD     0
#define NOR_FLASH   0x01

extern const S_DEV otherapp;

#endif
