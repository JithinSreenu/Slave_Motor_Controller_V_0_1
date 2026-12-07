/******************************************************************************
 * @file    adc_dual.h
 * @brief   EM04 DMC ADC Reader: Damper Angle Sensors + DRV8411A Current Sense
 ******************************************************************************/
#ifndef ADC_DUAL_H
#define ADC_DUAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t raw_adc1;       /* DA1_IN raw ADC (PA5 ADC1_IN10) */
    uint16_t raw_adc2;       /* DA2_IN raw ADC (PA6 ADC1_IN11) */
    uint16_t raw_m1_ifb;     /* M1_IFB_FLT raw (PB0 ADC1_IN15) */
    uint16_t raw_m2_ifb;     /* M2_IFB_FLT raw (PA7 ADC1_IN12) */
    float    spool1_angle;   /* Calibrated Damper 1 angle (%)  */
    float    spool2_angle;   /* Calibrated Damper 2 angle (%)  */
    float    m1_current_mA;  /* Motor 1 phase current (mA)     */
    float    m2_current_mA;  /* Motor 2 phase current (mA)     */
} DualSensor_Data_t;

extern DualSensor_Data_t g_sensors;

void ADC_DUAL_Init(void);
void ADC_DUAL_ReadAndUpdate(void);

#ifdef __cplusplus
}
#endif

#endif /* ADC_DUAL_H */
