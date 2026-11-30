/* Copyright (c) Balázs Gyimesi 2026-11-30. */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// br: the SDK's divider code, 1 (APB0 / 2) .. 8 (APB0 / 256)
void spi_hw_config(uint8_t br, uint8_t cpol, uint8_t cpha, uint8_t lsbFirst);
void spi_hw_disable(void);
int spi_hw_txe(void);
int spi_hw_rxne(void);
void spi_hw_send(uint8_t data);
uint8_t spi_hw_recv(void);
void spi_hw_wait_idle(void);

#ifdef __cplusplus
}
#endif
