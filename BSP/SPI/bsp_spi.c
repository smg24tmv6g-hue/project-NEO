//
// SPI总线
//

#include "bsp_spi.h"
#include "main.h"
#include <stddef.h>

extern SPI_HandleTypeDef hspi2;
extern SPI_HandleTypeDef hspi6;
#define BSP_SPI_TIMEOUT 100U

static SPI_HandleTypeDef *bsp_spi_handle(bsp_spi_bus_t bus) {
    switch (bus) {
        case BSP_SPI_2: return &hspi2;
        case BSP_SPI_6: return &hspi6;
        default: return NULL;
    }
}

int bsp_spi_transmit(bsp_spi_bus_t bus,const uint8_t *data,uint16_t len) {
    if (data==NULL || len==0) return -1;
    SPI_HandleTypeDef *h=bsp_spi_handle(bus);
    if (h==NULL) return -1;
    HAL_StatusTypeDef st=HAL_SPI_Transmit(h,(uint8_t *)data,len,BSP_SPI_TIMEOUT);
    return (st==HAL_OK)?0:-2;
}

int bsp_spi_transmit_receive(bsp_spi_bus_t bus,const uint8_t *tx,uint8_t *rx,uint16_t len) {
    if (tx==NULL || rx==NULL || len==0) return -1;
    SPI_HandleTypeDef *h=bsp_spi_handle(bus);
    if (h==NULL) return -1;
    HAL_StatusTypeDef st=HAL_SPI_TransmitReceive(h,(uint8_t *)tx,rx,len,BSP_SPI_TIMEOUT);
    return (st==HAL_OK)?0:-2;
}
