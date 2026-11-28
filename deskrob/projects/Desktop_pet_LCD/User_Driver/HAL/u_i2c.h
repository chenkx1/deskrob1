#ifndef __USER_IIC_H_
#define __USER_IIC_H_

#include <drv/iic.h>
#include <drv/pin.h>

#define IIC_SDA_PORT PORTB
#define IIC_SCL_PORT PORTB

#define IIC_SDA_PIN  PIN25
#define IIC_SCL_PIN  PIN24

#define IIC_SDA_PIN_FUNC  PB25_IIC1_SDA
#define IIC_SCL_PIN_FUNC  PB24_IIC1_SCL


#define IIC_DEV_1 1


extern csi_iic_t master_iic;


int iic_init(void);

#endif