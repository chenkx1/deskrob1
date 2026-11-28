#ifndef __USER_UART_H_
#define __USER_UART_H_

#include <stdio.h>
#include <string.h>
#include <drv/uart.h>
#include <drv/pin.h>

extern csi_uart_t ai_uart3;
extern volatile uint8_t ai_uart3_receive_flag;

void uart3_init(void);
uint16_t uart3_read_ring_buf(uint8_t *buf, uint16_t max_len);

extern csi_uart_t ai_uart2;
extern volatile uint8_t ai_uart2_receive_flag;

void uart2_init(void);
uint16_t uart2_read_ring_buf(uint8_t *buf, uint16_t max_len);

extern csi_uart_t user_uart1;
extern volatile uint8_t uart1_receive_flag;

void uart1_init(void);
uint16_t uart1_read_ring_buf(uint8_t *buf, uint16_t max_len);
void uart1_send_data(uint8_t *data, uint32_t size);

#endif