/*
 * bme280.c
 *
 *  Created on: Sep 30, 2026
 *      Author: Pavel
 */

#include "bme280.h"

#define CALIB_TP_START_ADR 	0x88
#define BME280_CALIB_TP_LEN  24

static I2C_Handle *bme280_hi2c; // почему указатель?
BME280_CalibData bme280_dig;

static uint8_t calib_tp[24];
static uint8_t calib_h[7];

static void BME280_set_config(uint8_t t_sb, uint8_t filter)
{
	uint8_t config = ((t_sb & 0x07) << 5) | ((filter & 0x07) << 2); // & 0x07 is for safety cause t_sb and filter is 3-bits values
	I2C_WriteReg(bme280_hi2c, BME280_ADR, CONFIG_ADR, config);
}

static void BME280_set_ctrl_hum(uint8_t osrs_h)
{
	uint8_t ctrl_hum = osrs_h & 0x07; // & 0x07 is for safety cause t_sb and filter is 3-bits values
	I2C_WriteReg(bme280_hi2c, BME280_ADR, CTRL_HUM_ADR, ctrl_hum);
}

static void BME280_set_ctrl_meas(uint8_t osrs_t, uint8_t osrs_p, uint8_t mode)
{
	uint8_t ctrl_meas = ((osrs_t & 0x07) << 5) | ((osrs_p & 0x07) << 2) | (mode & 0x03); // & 0x07 is for safety cause t_sb and filter is 3-bits values
	I2C_WriteReg(bme280_hi2c, BME280_ADR, CTRL_MEAS_ADR, ctrl_meas);
}


void BME280_Init(I2C_Handle *hi2c, uint8_t mode)
{
	bme280_hi2c = hi2c;
	I2C_WriteReg(hi2c, BME280_ADR, RES_ADR, 0xB6); // reset of bme280

	for (uint16_t i = 0; i < 1000; i++)
	{
		// waiting for im_update == 0;
		// better return error code like "BME280_ERR_TIMEOUT"
	    if (!(I2C_ReadReg(hi2c, BME280_ADR, STATUS_ADR)) & 0x1) break;
	}

	I2C_Read(hi2c, BME280_ADR, CALIB_TP_START_ADR, calib_tp, CALIB_TP_LEN); // 24 because bit #25 - is empty, bit 26 - is A1 for humidity
	I2C_Read(hi2c, BME280_ADR, CALIB_H_START_ADR, calib_h, CALIB_H_LEN);

	bme280_dig.dig_t1 = (uint16_t)calib_tp[0] | (calib_tp[1] << 8);
	bme280_dig.dig_t2 = (int16_t)(calib_tp[2] | (calib_tp[3] << 8));
	bme280_dig.dig_t3 = (int16_t)(calib_tp[4] | (calib_tp[5] << 8));

	bme280_dig.dig_p1 = (uint16_t)calib_tp[6] | (calib_tp[7] << 8);
	bme280_dig.dig_p2 = (int16_t)(calib_tp[8] | (calib_tp[9] << 8));
	bme280_dig.dig_p3 = (int16_t)(calib_tp[10] | (calib_tp[11] << 8));
	bme280_dig.dig_p4 = (int16_t)(calib_tp[12] | (calib_tp[13] << 8));
	bme280_dig.dig_p5 = (int16_t)(calib_tp[14] | (calib_tp[15] << 8));
	bme280_dig.dig_p6 = (int16_t)(calib_tp[16] | (calib_tp[17] << 8));
	bme280_dig.dig_p7 = (int16_t)(calib_tp[18] | (calib_tp[19] << 8));
	bme280_dig.dig_p8 = (int16_t)(calib_tp[20] | (calib_tp[21] << 8));
	bme280_dig.dig_p9 = (int16_t)(calib_tp[22] | (calib_tp[23] << 8));

	bme280_dig.dig_h1 = I2C_ReadReg(hi2c, BME280_ADR, 0xA1);
	bme280_dig.dig_h2 = (int16_t)(calib_h[0] | (calib_h[1] << 8));
	bme280_dig.dig_h3 = calib_h[2];
	// dig_H4: старший байт из calib_h[3] (0xE4), младшие 4 бита из calib_h[4] (0xE5)
	bme280_dig.dig_h4 = (int16_t)(((int8_t)calib_h[3] << 4) | (calib_h[4] & 0x0F));
	// dig_H5: старший байт из calib_h[5] (0xE6), младшие 4 бита из calib_h[4] >> 4 (0xE5[7:4])
	bme280_dig.dig_h5 = (int16_t)(((int8_t)calib_h[5] << 4) | (calib_h[4] >> 4));

	bme280_dig.dig_h6 = (int8_t)calib_h[6];

	BME280_set_config(0x5, 0x1);
	BME280_set_ctrl_hum(0x4);
	BME280_set_ctrl_meas(0x4 , 0x4, mode);
}

static uint8_t raw_data[8];

static void BME280_get_raw_data()
{
	I2C_Read(bme280_hi2c, BME280_ADR, RAW_DATA_ADR, raw_data, 8);
}

uint32_t BME280_get_raw_p()
{
	return (uint32_t)(raw_data[0] << 12) | (uint32_t)(raw_data[1] << 4) | (uint32_t)(raw_data[2] >> 4);
}

uint32_t BME280_get_raw_t()
{
	return (uint32_t)(raw_data[3] << 12) | (uint32_t)(raw_data[4] << 4) | (uint32_t)(raw_data[5] >> 4);
}

uint32_t BME280_get_raw_h()
{
	return (uint32_t)(raw_data[6] << 8) | raw_data[7];
}

static int32_t t_fine;
int32_t BME280_get_temperature()
{
	BME280_get_raw_data();
	int32_t adc_T = (int32_t)BME280_get_raw_t();
	int32_t var1, var2, T;

	var1 = (((adc_T >> 3) - ((int32_t)bme280_dig.dig_t1 << 1)) * ((int32_t)bme280_dig.dig_t2)) >> 11;
	//         adc/8                    dig_t1*2
	var2 = (((((adc_T >> 4) - ((int32_t)bme280_dig.dig_t1)) * ((adc_T >> 4) - ((int32_t)bme280_dig.dig_t1))) >> 12) * ((int32_t)bme280_dig.dig_t3)) >> 14;
	t_fine = var1 + var2;
	T = (t_fine * 5 + 128) >> 8;
	return T;
}


// Humidity is returned in %RH * 1024 format.
// Example: 47445 / 1024 = 46.33 %RH.
uint32_t BME280_get_humidity(void)
{
    //BME280_get_temperature();  // must be done first to update t_fine

    int32_t adc_H = (int32_t)BME280_get_raw_h();

    int32_t v_x1_u32r;

    v_x1_u32r = (t_fine - ((int32_t)76800));
    v_x1_u32r = (((((adc_H << 14) - (((int32_t)bme280_dig.dig_h4) << 20) - (((int32_t)bme280_dig.dig_h5) * v_x1_u32r)) +
                ((int32_t)16384)) >> 15) * (((((((v_x1_u32r * ((int32_t)bme280_dig.dig_h6)) >> 10) *
                (((v_x1_u32r * ((int32_t)bme280_dig.dig_h3)) >> 11) + ((int32_t)32768))) >> 10) + ((int32_t)2097152)) *
                ((int32_t)bme280_dig.dig_h2) + 8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)bme280_dig.dig_h1)) >> 4));

    // Ограничение диапазона
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);

    return (uint32_t)(v_x1_u32r >> 12);
}

uint32_t BME280_get_pressure(void)
{
	//BME280_get_temperature();  // must be done first to update t_fine
	int32_t adc_P = (int32_t)BME280_get_raw_p();

	int64_t var1, var2, p;

	var1 = ((int64_t)t_fine) - 128000;
	var2 = var1 * var1 * (int64_t)bme280_dig.dig_p6;
	var2 = var2 + ((var1 * (int64_t)bme280_dig.dig_p5) << 17);
	var2 = var2 + (((int64_t)bme280_dig.dig_p4) << 35);
	var1 = ((var1 * var1 * (int64_t)bme280_dig.dig_p3) >> 8) + ((var1 * (int64_t)bme280_dig.dig_p2) << 12);
	var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)bme280_dig.dig_p1) >> 33;

	if (var1 == 0)
	{
		return 0; // Избегаем деления на ноль
	}

	p = 1048576 - adc_P;
	p = (((p << 31) - var2) * 3125) / var1;
	var1 = (((int64_t)bme280_dig.dig_p9) * (p >> 13) * (p >> 13)) >> 25;
	var2 = (((int64_t)bme280_dig.dig_p8) * p) >> 19;
	p = ((p + var1 + var2) >> 8) + (((int64_t)bme280_dig.dig_p7) << 4);

	return (uint32_t)p;
}


