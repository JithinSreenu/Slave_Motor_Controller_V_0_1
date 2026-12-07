/******************************************************************************
 * @file    poly_sensor.c
 * @brief   5th-order polynomial sensor calibration implementation
 ******************************************************************************/

#include "poly_sensor.h"
#include "main.h"
#include <string.h>

#define POLY_FLASH_SECTOR_ADDR   0x080FE000  /* Page in Bank 1 high flash */
#define POLY_MAGIC               0x504F4C59  /* 'POLY' */

static Poly_Calib_t g_calib[POLY_SENSOR_COUNT];
static uint8_t      g_poly_initialized = 0;

/* Simple CRC16 for Flash validation */
static uint16_t poly_crc16(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 1) crc = (crc >> 1) ^ 0xA001;
            else crc >>= 1;
        }
    }
    return crc;
}

void POLY_ResetDefaults(uint8_t sensor_idx)
{
    if (sensor_idx >= POLY_SENSOR_COUNT) return;

    /*
     * Default calibration:
     * Linear map from ADC 200..3800 to 0.00%..100.00%
     * y = a1*x + a0
     * delta_y = 100.0, delta_x = 3600.0 => a1 = 100.0 / 3600.0 = 0.0277778
     * a0 = -200 * 0.0277778 = -5.55556
     * a2 = a3 = a4 = a5 = 0.0
     */
    /* [EDIT GUIDE] Edit default linear/polynomial fallback coefficients below when
     * Flash sector 0x080FE000 has not yet been programmed via GUI `SAVE_FLASH`. */
    g_calib[sensor_idx].a[0] = -5.555556f;
    g_calib[sensor_idx].a[1] = 0.02777778f;
    g_calib[sensor_idx].a[2] = 0.0f;
    g_calib[sensor_idx].a[3] = 0.0f;
    g_calib[sensor_idx].a[4] = 0.0f;
    g_calib[sensor_idx].a[5] = 0.0f;
    g_calib[sensor_idx].x_min = 0.0f;
    g_calib[sensor_idx].x_max = 4095.0f;
    g_calib[sensor_idx].y_min = 0.0f;
    g_calib[sensor_idx].y_max = 100.0f;
}

void POLY_Init(void)
{
    POLY_ResetDefaults(0);
    POLY_ResetDefaults(1);

    /* Attempt to read stored calibration from Flash */
    const Poly_FlashConfig_t *cfg = (const Poly_FlashConfig_t *)POLY_FLASH_SECTOR_ADDR;
    if (cfg->magic == POLY_MAGIC) {
        uint16_t expected_crc = poly_crc16((const uint8_t *)&cfg->calib, sizeof(cfg->calib));
        if (cfg->crc == expected_crc) {
            memcpy(g_calib, cfg->calib, sizeof(g_calib));
        }
    }

    g_poly_initialized = 1;
}

float POLY_Evaluate(uint8_t sensor_idx, float raw_adc)
{
    if (sensor_idx >= POLY_SENSOR_COUNT) return 0.0f;

    const Poly_Calib_t *c = &g_calib[sensor_idx];

    /* Clamp raw input within bounds */
    float x = raw_adc;
    if (x < c->x_min) x = c->x_min;
    if (x > c->x_max) x = c->x_max;

    /*
     * Horner's Rule Evaluation:
     * y = (((((a5 * x + a4) * x + a3) * x + a2) * x + a1) * x + a0)
     */
    float y = c->a[5];
    y = y * x + c->a[4];
    y = y * x + c->a[3];
    y = y * x + c->a[2];
    y = y * x + c->a[1];
    y = y * x + c->a[0];

    /* Output clamping */
    if (y < c->y_min) y = c->y_min;
    if (y > c->y_max) y = c->y_max;

    return y;
}

void POLY_SetCoeffs(uint8_t sensor_idx, const float coeffs[POLY_COEFF_COUNT])
{
    if (sensor_idx >= POLY_SENSOR_COUNT || !coeffs) return;
    for (int i = 0; i < POLY_COEFF_COUNT; i++) {
        g_calib[sensor_idx].a[i] = coeffs[i];
    }
}

void POLY_GetCoeffs(uint8_t sensor_idx, float coeffs_out[POLY_COEFF_COUNT])
{
    if (sensor_idx >= POLY_SENSOR_COUNT || !coeffs_out) return;
    for (int i = 0; i < POLY_COEFF_COUNT; i++) {
        coeffs_out[i] = g_calib[sensor_idx].a[i];
    }
}

void POLY_SetClamps(uint8_t sensor_idx, float y_min, float y_max)
{
    if (sensor_idx >= POLY_SENSOR_COUNT) return;
    g_calib[sensor_idx].y_min = y_min;
    g_calib[sensor_idx].y_max = y_max;
}

uint8_t POLY_SaveToFlash(void)
{
    Poly_FlashConfig_t cfg;
    cfg.magic = POLY_MAGIC;
    memcpy(cfg.calib, g_calib, sizeof(g_calib));
    cfg.crc = poly_crc16((const uint8_t *)cfg.calib, sizeof(cfg.calib));

    HAL_FLASH_Unlock();

    /* Erase page */
    FLASH_EraseInitTypeDef erase;
    uint32_t page_error = 0;
    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.Banks     = FLASH_BANK_1;
    erase.Page      = (POLY_FLASH_SECTOR_ADDR - 0x08000000) / FLASH_PAGE_SIZE;
    erase.NbPages   = 1;

    if (HAL_FLASHEx_Erase(&erase, &page_error) != HAL_OK) {
        HAL_FLASH_Lock();
        return 1;
    }

    /* Program quadwords (16 bytes at a time on STM32U5) */
    uint32_t *p_src = (uint32_t *)&cfg;
    uint32_t dest = POLY_FLASH_SECTOR_ADDR;
    uint32_t words = (sizeof(Poly_FlashConfig_t) + 15) / 16 * 4;

    for (uint32_t i = 0; i < words; i += 4) {
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_QUADWORD, dest + i * 4, (uint32_t)&p_src[i]) != HAL_OK) {
            HAL_FLASH_Lock();
            return 2;
        }
    }

    HAL_FLASH_Lock();
    return 0;
}
