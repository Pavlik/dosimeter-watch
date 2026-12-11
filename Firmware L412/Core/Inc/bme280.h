/*
 * bme280.h
 *
 *  Created on: Sep 30, 2026
 *      Author: Pavel
 */

#ifndef INC_BME280_H_
#define INC_BME280_H_

#include "stdint.h"
#include "i2c_driver.h"

#define BME280_ADR 0x76

#define ID_ADR 	0xD0
#define RES_ADR 0xE0

/*
 * dig_T1...T3 - for temperature
 *
 * 0x88/0x89 dig_T1[7:0]/[15:8] - uint16_t
 * 0x8A/0x8B dig_T2[7:0]/[15:8] - int16_t
 * 0x8C/0x8D dig_T3[7:0]/[15:8] - int16_t
 *
 * dig_P1...P9 - for pressure
 *
 * 0x8E/0x8F dig_P1[7:0]/[15:8] - uint16_t
 * 0x90/0x91 dig_P2[7:0]/[15:8] - int16_t
 * 0x92/0x93 dig_P3[7:0]/[15:8] - int16_t
 * 0x94/0x95 dig_P4[7:0]/[15:8] - int16_t
 * 0x96/0x97 dig_P5[7:0]/[15:8] - int16_t
 * 0x98/0x99 dig_P6[7:0]/[15:8] - int16_t
 * 0x9A/0x9B dig_P7[7:0]/[15:8] - int16_t
 * 0x9C/0x9D dig_P8[7:0]/[15:8] - int16_t
 * 0x9E/0x9F dig_P9[7:0]/[15:8] - int16_t
 *
 * dig_H1 - one koef for humidity
 * 0xA1 dig_H1[7:0] - uint8_t
 *
 * */

#define CALIB_TP_START_ADR 	0x88
#define CALIB_TP_LEN 		24

/*
 * dig_H2...H6 - for humidity
 *
 * 0xE1/0xE2 dig_H2[7:0]/[15:8] - int16_t
 * 0xE3 dig_H3[7:0] - uint8_t
 * 0xE4/0xE5[3:0] dig_H4[11:4]/[3:0] - int16_t
 * 0xE5[7:4]/0xE6 dig_H5[3:0]/[11:4] - uint16_t
 * 0xE7 dig_H6 - int8_t
 * */


#define CALIB_H_START_ADR 	0xE1
#define CALIB_H_LEN 		7

#define CTRL_HUM_ADR 	0xF2
#define STATUS_ADR 		0XF3

#define CTRL_MEAS_ADR 	0XF4

#define SLEEP_MODE 		0x00
#define FORCED_MODE 	0x1
#define NORMAL_MODE 	0x3

#define CONFIG_ADR 		0XF5

#define RAW_DATA_ADR 	0xF7

#define PRESS_MSB_ADR 	0XF7
#define PRESS_LSB_ADR 	0XF8
#define PRESS_XLSB_ADR 	0XF9

#define TEMP_MSB_ADR 	0XFA
#define TEMP_LSB_ADR 	0XFB
#define TEMP_XLSB_ADR 	0XFC

#define HUM_MSB_ADR 	0XFD
#define HUM_LSB_ADR 	0XFE

typedef struct
{
	I2C_Handle *i2c;
	uint16_t dig_t1;
	int16_t dig_t2;
	int16_t dig_t3;

	uint16_t dig_p1;
	int16_t dig_p2, dig_p3, dig_p4, dig_p5, dig_p6, dig_p7, dig_p8, dig_p9;

	uint8_t dig_h1;
	int16_t dig_h2;
	uint8_t dig_h3;
	int16_t dig_h4;
	int16_t dig_h5;
	int8_t dig_h6;

}BME280_CalibData;

void BME280_Init(I2C_Handle *hi2c, uint8_t mode);

uint32_t BME280_get_raw_p();
uint32_t BME280_get_raw_t();
uint32_t BME280_get_raw_h();

int32_t BME280_get_temperature();
uint32_t BME280_get_humidity();
uint32_t BME280_get_pressure(void);



#endif /* INC_BME280_H_ */
