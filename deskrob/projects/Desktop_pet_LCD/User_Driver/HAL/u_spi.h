#ifndef __USER_SPI_H_
#define __USER_SPI_H_

#include <drv/spi.h>
#include <drv/pin.h>

#define SPI_MOSI_PORT PORTA
#define SPI_MISO_PORT PORTA
#define SPI_SCK_PORT  PORTA
#define SPI_CS_PORT   PORTA

#define SPI_MOSI_PIN  PIN25
#define SPI_MISO_PIN  PIN26
#define SPI_SCK_PIN   PIN24
#define SPI_CS_PIN    PIN7

#define SPI_MOSI_PIN_FUNC  PA25_SPI0_MOSI
#define SPI_MISO_PIN_FUNC  PA26_SPI0_MISO
#define SPI_SCK_PIN_FUNC   PA24_SPI0_SCK
#define SPI_CS_PIN_FUNC    PIN_FUNC_GPIO

#define SPI_DEV_0 0


int spi_init(void);

#endif