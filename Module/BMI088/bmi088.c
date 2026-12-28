//
// BMI088
//

#include "bmi088.h"
#include "bsp_gpio.h"
#include "bsp_spi.h"
#include "bsp_time.h"
#include <stdio.h>

static int acc_read_region(uint8_t region,uint8_t *buf,uint16_t len) {
    uint8_t tx[16+2]={0};
    uint8_t rx[16+2]={0};
    if (len>16) return -1;
    tx[0]=region|0x80;

    bsp_gpio_write(BSP_GPIO_IMU_ACC_CS,false);
    int ret=bsp_spi_transmit_receive(BSP_SPI_2,tx,rx,len+2);
    bsp_gpio_write(BSP_GPIO_IMU_ACC_CS,true);
    if (ret!=0) return -2;

    for (uint16_t i=0;i<len;i++) {
        buf[i]=rx[i+2];
    }
    return 0;
}

static int gyro_read_region(uint8_t region,uint8_t *buf,uint16_t len) {
    uint8_t tx[16+1]={0};
    uint8_t rx[16+1]={0};
    if (len>16) return -1;
    tx[0]=region|0x80;

    bsp_gpio_write(BSP_GPIO_IMU_GYRO_CS,false);
    int ret=bsp_spi_transmit_receive(BSP_SPI_2,tx,rx,len+1);
    bsp_gpio_write(BSP_GPIO_IMU_GYRO_CS,true);
    if (ret!=0) return -2;

    for (uint16_t i=0;i<len;i++) {
        buf[i]=rx[i+1];
    }
    return 0;
}

static int acc_write_reg(uint8_t reg,uint8_t val) {
    uint8_t tx[2]={(uint8_t)(reg&0x7F),val};
    bsp_gpio_write(BSP_GPIO_IMU_ACC_CS,false);
    int ret=bsp_spi_transmit(BSP_SPI_2,tx,2);
    bsp_gpio_write(BSP_GPIO_IMU_ACC_CS,true);
    return (ret==0)?0:-2;
}

static int gyro_write_reg(uint8_t reg,uint8_t val) {
    uint8_t tx[2]={(uint8_t)(reg&0x7F),val};
    bsp_gpio_write(BSP_GPIO_IMU_GYRO_CS,false);
    int ret=bsp_spi_transmit(BSP_SPI_2,tx,2);
    bsp_gpio_write(BSP_GPIO_IMU_GYRO_CS,true);
    return (ret==0)?0:-2;
}

int bmi088_init(void) {
    uint8_t id=0;

    bsp_gpio_write(BSP_GPIO_IMU_ACC_CS,true);
    bsp_gpio_write(BSP_GPIO_IMU_GYRO_CS,true);

    if (acc_read_region(0x00,&id,1)!=0) {
        printf("acc spi err\r\n");
        return -1;
    }
    printf("acc id = 0x%02X (expect 0x1E)\r\n",id);
    if (id!=0x1E) return -2;

    if (gyro_read_region(0x00,&id,1)!=0) {
        printf("gyro spi err\r\n");
        return -3;
    }
    printf("gyro id = 0x%02X (expect 0x0F)\r\n",id);
    if (id!=0x0F) return -4;

    return 0;
}

int bmi088_config(void) {
    uint8_t v=0;

    gyro_write_reg(0x14,0xB6); //陀螺仪复位
    bsp_delay_ms(30);
    gyro_write_reg(0x0F,0x00); //量程±2000dps
    gyro_write_reg(0x10,0x07); //ODR100Hz

    acc_write_reg(0x7E,0xB6); //acc复位
    bsp_delay_ms(80);
    acc_read_region(0x1D,&v,1); //dummy read，复位后先恢复SPI访问
    acc_write_reg(0x7D,0x04); //先使能acc
    bsp_delay_ms(5);
    acc_write_reg(0x7C,0x00); //再退出suspend
    bsp_delay_ms(5);
    acc_write_reg(0x41,0x01); //量程±6g
    bsp_delay_ms(1);
    acc_write_reg(0x40,0xA8); //ODR100Hz
    bsp_delay_ms(10);

    acc_read_region(0x41,&v,1);
    printf("acc_range=0x%02X(expect 0x01)\r\n",v);
    acc_read_region(0x40,&v,1);
    printf("acc_conf=0x%02X\r\n",v);
    acc_read_region(0x7C,&v,1);
    printf("acc_pwr_conf=0x%02X (expect 0x00)\r\n",v);
    acc_read_region(0x7D,&v,1);
    printf("acc_pwr_ctrl=0x%02X(expect 0x04)\r\n",v);
    gyro_read_region(0x0F,&v,1);
    printf("gyro_range=0x%02X(expect 0x00)\r\n",v);
    return 0;
}

int bmi088_read_raw(int16_t acc[3],int16_t gyro[3]) {
    uint8_t b[6];
    if (acc_read_region(0x12,b,6)!=0) return -1;
    for (int i=0;i<3;i++) {
        acc[i]=(int16_t)(((uint16_t)b[2*i+1]<<8)|b[2*i]);
    }
    if (gyro_read_region(0x02,b,6)!=0) return -2;
    for (int i=0;i<3;i++) {
        gyro[i]=(int16_t)(((uint16_t)b[2*i+1]<<8)|b[2*i]);
    }
    return 0;
}

int bmi088_read_scaled(float acc_mg[3],float gyro_dps[3]) {
    int16_t a[3],g[3];
    if (bmi088_read_raw(a,g)!=0) return -1;
    for (int i=0;i<3;i++) {
        acc_mg[i]=a[i]*1000.0f/BMI088_ACC_LSB_PER_G;
        gyro_dps[i]=g[i]/BMI088_GYRO_LSB_PER_DPS;
    }
    return 0;
}
