/******************************************************************************
 * @file    motor_pid.h
 * @brief   Configurable Dual PID Loop Controller for Slave Spool Actuators
 ******************************************************************************/

#ifndef MOTOR_PID_H
#define MOTOR_PID_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    /* PID Gains */
    float Kp;
    float Ki;
    float Kd;

    /* Gain Limits (Clamps) */
    float Kp_limit;
    float Ki_limit;
    float Kd_limit;

    /* Output & Integral Bounds */
    float out_min;           /* Minimum output (e.g. -1000.0f or 0.0f) */
    float out_max;           /* Maximum output (e.g. +1000.0f) */
    float integral_max;      /* Anti-windup integral clamp */

    /* Deadband */
    float deadband;          /* Minimum absolute error required to actuate */

    /* Derivative filter coefficient (0.0 to 1.0, 1.0 = unfiltered) */
    float d_filter_alpha;

    /* State Variables */
    float setpoint;          /* Target angle from master (deg or %) */
    float feedback;          /* Current spool angle from polynomial (deg or %) */
    float error;             /* e(t) = setpoint - feedback */
    float prev_error;
    float integral;
    float derivative;

    /* Individual Component Outputs (For GUI Telemetry) */
    float p_term;
    float i_term;
    float d_term;
    float output;

    /* Execution stats */
    uint32_t compute_count;
} PID_Controller_t;

/**
 * @brief  Initialize a PID controller with default tunings and limits
 */
void PID_Init(PID_Controller_t *pid, float kp, float ki, float kd,
              float kp_lim, float ki_lim, float kd_lim,
              float out_min, float out_max);

/**
 * @brief  Compute PID step
 * @param  pid: Pointer to controller instance
 * @param  setpoint: Desired command angle
 * @param  feedback: Measured spool angle from 5th-order polynomial
 * @param  dt: Time delta in seconds (e.g. 0.000025f for 40kHz, 0.001f for 1kHz)
 * @return Saturated control effort output
 */
float PID_Compute(PID_Controller_t *pid, float setpoint, float feedback, float dt);

/**
 * @brief  Update Kp, Ki, Kd gains respecting configured limits
 */
void PID_SetTunings(PID_Controller_t *pid, float kp, float ki, float kd);

/**
 * @brief  Set gain limits and output clamps
 */
void PID_SetLimits(PID_Controller_t *pid, float kp_lim, float ki_lim, float kd_lim,
                   float out_min, float out_max);

/**
 * @brief  Reset integral and derivative states (e.g. on mode switch or stop)
 */
void PID_Reset(PID_Controller_t *pid);

#ifdef __cplusplus
}
#endif

#endif /* MOTOR_PID_H */
