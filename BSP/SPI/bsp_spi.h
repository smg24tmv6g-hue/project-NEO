//
// SPI总线
//

#ifndef PROJECTNEO_BSP_SPI_H
#define PROJECTNEO_BSP_SPI_H

#include <stdint.h>

typedef enum {
    BSP_SPI_2=0,
    BSP_SPI_6,
}bsp_spi_bus_t;

int bsp_spi_transmit(bsp_spi_bus_t bus,const uint8_t *data,uint16_t len);
int bsp_spi_transmit_receive(bsp_spi_bus_t bus,const uint8_t *tx,uint8_t *rx,uint16_t len);

#endif //PROJECTNEO_BSP_SPI_H
