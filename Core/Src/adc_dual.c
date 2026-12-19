/******************************************************************************
 * @file    adc_dual.c
 * @brief   EM04 DMC Dual Damper Sensor & Motor Current ADC Reader
 ******************************************************************************/
#include "adc_dual.h"
#include "poly_sensor.h"
#include "main.h"
#include <math.h>

extern ADC_HandleTypeDef hadc1;

DualSensor_Data_t g_sensors = {0};

/* [EDIT GUIDE] Increase SAMPLES_OVERSAMPLING (4..16) for smoother readings if CPU budget allows.
 * Switch between 2x single-ended (PA5/PA6) and 2x SIN/COS (PA5+PA6, PB1+PC0) via DMC_SENSOR_MODE_SINCOS. */
#define SAMPLES_OVERSAMPLING 8
#define ADC_VREF_V           DMC_ADC_VREF_V
#define ADC_MAX_CNT          4095.0f

#if DMC_SENSOR_MODE_SINCOS
static float sincos_to_percent(uint16_t sin_raw, uint16_t cos_raw)
{
    const float vmid = ADC_VREF_V * 0.5f;   /* 1.25 V @ 2.5V VREFBUF, 1.65 V @ 3.3V VREF+ */
    float vsin = ((float)sin_raw * ADC_VREF_V / ADC_MAX_CNT) - vmid;
    float vcos = ((float)cos_raw * ADC_VREF_V / ADC_MAX_CNT) - vmid;
    float deg  = atan2f(vsin, vcos) * 57.2957795f;
    if (deg < 0.0f) deg += 360.0f;
    return (deg / 360.0f) * 100.0f;
}
#endif

static uint16_t read_single_channel(uint32_t channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel      = channel;
    sConfig.Rank         = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_68CYCLES;
    sConfig.SingleDiff   = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset       = 0;

    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    uint32_t sum = 0;
    for (int i = 0; i < SAMPLES_OVERSAMPLING; i++) {
        HAL_ADC_Start(&hadc1);
        if (HAL_ADC_PollForConversion(&hadc1, 5) == HAL_OK) {
            sum += HAL_ADC_GetValue(&hadc1);
        }
        HAL_ADC_Stop(&hadc1);
    }
    return (uint16_t)(sum / SAMPLES_OVERSAMPLING);
}

void ADC_DUAL_Init(void)
{
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);
}

void ADC_DUAL_ReadAndUpdate(void)
{
    /* Shared front-end inputs (SlaveCard.pdf Page 4):
     *   PA5 (ADC1_IN10): DA1.IN / DA1.SIN_FLT
     *   PA6 (ADC1_IN11): DA2.IN / DA1.COS_FLT */
    g_sensors.raw_adc1 = read_single_channel(ADC_CHANNEL_10);
    g_sensors.raw_adc2 = read_single_channel(ADC_CHANNEL_11);

#if DMC_SENSOR_MODE_SINCOS
    /* 2x Quadrature SIN/COS mode (2 SIN + 2 COS = 4 ADC pins):
     *   Damper 1: PA5 (DA1.SIN) + PA6 (DA1.COS)
     *   Damper 2: PB1 (DA2.SIN) + PC0 (DA2.COS) */
    uint16_t da2_sin_raw = read_single_channel(ADC_CHANNEL_16);
    uint16_t da2_cos_raw = read_single_channel(ADC_CHANNEL_1);
    g_sensors.spool1_angle = sincos_to_percent(g_sensors.raw_adc1, g_sensors.raw_adc2);
    g_sensors.spool2_angle = sincos_to_percent(da2_sin_raw, da2_cos_raw);
#else
    /* 2x Single-ended analog damper sensors: PA5 (DA1.IN) & PA6 (DA2.IN) */
    g_sensors.spool1_angle = POLY_Evaluate(0, (float)g_sensors.raw_adc1);
    g_sensors.spool2_angle = POLY_Evaluate(1, (float)g_sensors.raw_adc2);
#endif

    /* Motor phase current feedback: M1_IFB_FLT (PB0 IN15), M2_IFB_FLT (PA7 IN12) */
    g_sensors.raw_m1_ifb = read_single_channel(ADC_CHANNEL_15);
    g_sensors.raw_m2_ifb = read_single_channel(ADC_CHANNEL_12);

    float v1 = ((float)g_sensors.raw_m1_ifb * ADC_VREF_V) / ADC_MAX_CNT;
    float v2 = ((float)g_sensors.raw_m2_ifb * ADC_VREF_V) / ADC_MAX_CNT;
    g_sensors.m1_current_mA = v1 * DMC_MOTOR_CURRENT_SCALE_MA_V;
    g_sensors.m2_current_mA = v2 * DMC_MOTOR_CURRENT_SCALE_MA_V;
}
