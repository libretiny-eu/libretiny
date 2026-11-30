/* Copyright (c) Balázs Gyimesi 2026-11-30. */

// The SDK's SPI HAL in C: hal_spi.h includes reg_spi.h, which does not compile as C++.

#include "spi_hw.h"

#include <hal/hal_spi.h>
#include <reg/reg_spi.h>

#define SPI_BASE SPI0_BASE

void spi_hw_config(uint8_t br, uint8_t cpol, uint8_t cpha, uint8_t lsbFirst) {
	spi_init_type_def init;
	memset(&init, 0, sizeof(init));
	init.spi_direction			 = SPI_DIRECTION_2LINES_FULLDUPLEX;
	init.spi_mode				 = SPI_MODE_MASTER;
	init.spi_data_size			 = SPI_DATASIZE_8B;
	init.spi_cpol				 = cpol ? SPI_CPOL_HIGH : SPI_CPOL_LOW;
	init.spi_cpha				 = cpha ? SPI_CPHA_2EDGE : SPI_CPHA_1EDGE;
	init.spi_nss_mode			 = SPI_NSS_SOFT;
	init.spi_baud_rate_prescaler = (spi_baud_rate_precaler_t)br;
	init.spi_first_bit			 = lsbFirst ? SPI_FIRST_BIT_LSB : SPI_FIRST_BIT_MSB;
	init.spi_crc_polynomial		 = 7; // SDK default; CRC is not used

	hal_spi_wait_bus_idle(SPI_BASE, 100000);
	hal_spi_en(SPI_BASE, HAL_DISABLE);
	hal_spi_init(SPI_BASE, &init);
	// software NSS held high: a master never sees a mode fault from an unconnected NSS input
	spi_ssi_setf(SPI_BASE, 1);
	hal_spi_ssoe_en(SPI_BASE, HAL_DISABLE);
	hal_spi_en(SPI_BASE, HAL_ENABLE);
}

void spi_hw_disable(void) {
	hal_spi_wait_bus_idle(SPI_BASE, 100000);
	hal_spi_en(SPI_BASE, HAL_DISABLE);
}

int spi_hw_txe(void) {
	return hal_spi_get_status_flag(SPI_BASE, SPI_STATUS_FLAG_TXE);
}

int spi_hw_rxne(void) {
	return hal_spi_get_status_flag(SPI_BASE, SPI_STATUS_FLAG_RXNE);
}

void spi_hw_send(uint8_t data) {
	hal_spi_send_data(SPI_BASE, data);
}

uint8_t spi_hw_recv(void) {
	return (uint8_t)hal_spi_recv_data(SPI_BASE);
}

void spi_hw_wait_idle(void) {
	hal_spi_wait_bus_idle(SPI_BASE, 100000);
}
