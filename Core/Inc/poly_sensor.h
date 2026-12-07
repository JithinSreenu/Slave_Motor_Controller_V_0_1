/******************************************************************************
 * @file    poly_sensor.h
 * @brief   5th-order polynomial sensor calibration for Dual Spool Angle sensors
 * @details Evaluates y = a5*x^5 + a4*x^4 + a3*x^3 + a2*x^2 + a1*x + a0
 *          using Horner's method on ARM Cortex-M33 FPU.
 *          Provides persistent Flash storage for coefficient sets.
 ******************************************************************************/

#ifndef POLY_SENSOR_H
#define POLY_SENSOR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define POLY_SENSOR_COUNT       2
#define POLY_ORDER              5
#define POLY_COEFF_COUNT        6  /* a0, a1, a2, a3, a4, a5 */

/* Polynomial calibration coefficient structure */
typedef struct {
    float a[POLY_COEFF_COUNT]; /* a0 (offset), a1 (linear), a2, a3, a4, a5 */
    float x_min;               /* Minimum valid ADC raw count (e.g. 0) */
    float x_max;               /* Maximum valid ADC raw count (e.g. 4095) */
    float y_min;               /* Clamped output min (e.g. 0.0 deg or 0.0%) */
    float y_max;               /* Clamped output max (e.g. 100.0 deg or 100.0%) */
} Poly_Calib_t;

/* Flash persistent storage wrapper */
typedef struct {
    uint32_t     magic;        /* 0x504F4C59 = "POLY" */
    Poly_Calib_t calib[POLY_SENSOR_COUNT];
    uint16_t     crc;
} Poly_FlashConfig_t;

/**
 * @brief  Initialize polynomial sensor module & load saved calibration from flash
 */
void POLY_Init(void);

/**
 * @brief  Evaluate 5th-order polynomial for given sensor and raw ADC input
 * @param  sensor_idx: 0 for Motor 1 Spool, 1 for Motor 2 Spool
 * @param  raw_adc: Raw ADC count (0 - 4095)
 * @return Calibrated spool angle (y)
 */
float POLY_Evaluate(uint8_t sensor_idx, float raw_adc);

/**
 * @brief  Set polynomial coefficients for a sensor
 * @param  sensor_idx: 0 or 1
 * @param  coeffs: Array of 6 floats [a0, a1, a2, a3, a4, a5]
 */
void POLY_SetCoeffs(uint8_t sensor_idx, const float coeffs[POLY_COEFF_COUNT]);

/**
 * @brief  Get current polynomial coefficients for a sensor
 * @param  sensor_idx: 0 or 1
 * @param  coeffs_out: Destination array of 6 floats
 */
void POLY_GetCoeffs(uint8_t sensor_idx, float coeffs_out[POLY_COEFF_COUNT]);

/**
 * @brief  Set output min/max clamps for a sensor
 */
void POLY_SetClamps(uint8_t sensor_idx, float y_min, float y_max);

/**
 * @brief  Save current calibration curves to Flash memory
 * @return 0 on success, non-zero on error
 */
uint8_t POLY_SaveToFlash(void);

/**
 * @brief  Reset polynomial to default linear factory calibration
 */
void POLY_ResetDefaults(uint8_t sensor_idx);

#ifdef __cplusplus
}
#endif

#endif /* POLY_SENSOR_H */
