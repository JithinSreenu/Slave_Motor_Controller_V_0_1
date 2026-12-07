/******************************************************************************
 * @file    motor_pid.c
 * @brief   Dual PID Loop Controller implementation
 ******************************************************************************/

#include "motor_pid.h"
#include <math.h>

void PID_Init(PID_Controller_t *pid, float kp, float ki, float kd,
              float kp_lim, float ki_lim, float kd_lim,
              float out_min, float out_max)
{
    if (!pid) return;

    pid->Kp_limit = (kp_lim > 0.0f) ? kp_lim : 1000.0f;
    pid->Ki_limit = (ki_lim > 0.0f) ? ki_lim : 500.0f;
    pid->Kd_limit = (kd_lim > 0.0f) ? kd_lim : 100.0f;

    pid->Kp = (kp > pid->Kp_limit) ? pid->Kp_limit : ((kp < 0.0f) ? 0.0f : kp);
    pid->Ki = (ki > pid->Ki_limit) ? pid->Ki_limit : ((ki < 0.0f) ? 0.0f : ki);
    pid->Kd = (kd > pid->Kd_limit) ? pid->Kd_limit : ((kd < 0.0f) ? 0.0f : kd);

    pid->out_min = out_min;
    pid->out_max = out_max;
    pid->integral_max = (out_max > 0.0f) ? out_max : 1000.0f;

    /* [EDIT GUIDE] Tune deadband (% error ignored) and d_filter_alpha (0.0..1.0 LPF) here;
     * initial Kp/Ki/Kd and gain clamps are configured in main.c -> PID_Init(). */
    pid->deadband = 0.05f;           /* 0.05% deadband */
    pid->d_filter_alpha = 0.8f;      /* Low-pass filter for derivative */

    pid->setpoint = 0.0f;
    pid->feedback = 0.0f;
    pid->error = 0.0f;
    pid->prev_error = 0.0f;
    pid->integral = 0.0f;
    pid->derivative = 0.0f;

    pid->p_term = 0.0f;
    pid->i_term = 0.0f;
    pid->d_term = 0.0f;
    pid->output = 0.0f;
    pid->compute_count = 0;
}

float PID_Compute(PID_Controller_t *pid, float setpoint, float feedback, float dt)
{
    if (!pid || dt <= 0.0f) return 0.0f;

    pid->setpoint = setpoint;
    pid->feedback = feedback;

    float err = setpoint - feedback;

    /* Apply deadband */
    if (fabsf(err) < pid->deadband) {
        err = 0.0f;
    }
    pid->error = err;

    /* Proportional Term */
    pid->p_term = pid->Kp * err;

    /* Integral Term with Anti-Windup Clamping */
    pid->integral += err * dt;
    float max_i = (pid->Ki > 0.0001f) ? (pid->integral_max / pid->Ki) : pid->integral_max;
    if (pid->integral > max_i)  pid->integral = max_i;
    if (pid->integral < -max_i) pid->integral = -max_i;
    pid->i_term = pid->Ki * pid->integral;

    /* Derivative Term with Low-Pass Filtering */
    float raw_d = (err - pid->prev_error) / dt;
    pid->derivative = pid->d_filter_alpha * raw_d + (1.0f - pid->d_filter_alpha) * pid->derivative;
    pid->d_term = pid->Kd * pid->derivative;

    pid->prev_error = err;

    /* Total Output */
    float total = pid->p_term + pid->i_term + pid->d_term;

    /* Clamp Output to configured range [out_min, out_max] */
    if (total > pid->out_max) total = pid->out_max;
    if (total < pid->out_min) total = pid->out_min;

    pid->output = total;
    pid->compute_count++;

    return total;
}

void PID_SetTunings(PID_Controller_t *pid, float kp, float ki, float kd)
{
    if (!pid) return;

    /* Enforce gain limits */
    if (kp > pid->Kp_limit) kp = pid->Kp_limit;
    if (kp < 0.0f) kp = 0.0f;

    if (ki > pid->Ki_limit) ki = pid->Ki_limit;
    if (ki < 0.0f) ki = 0.0f;

    if (kd > pid->Kd_limit) kd = pid->Kd_limit;
    if (kd < 0.0f) kd = 0.0f;

    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
}

void PID_SetLimits(PID_Controller_t *pid, float kp_lim, float ki_lim, float kd_lim,
                   float out_min, float out_max)
{
    if (!pid) return;

    if (kp_lim > 0.0f) pid->Kp_limit = kp_lim;
    if (ki_lim > 0.0f) pid->Ki_limit = ki_lim;
    if (kd_lim > 0.0f) pid->Kd_limit = kd_lim;

    pid->out_min = out_min;
    pid->out_max = out_max;

    /* Re-enforce current gains against new limits */
    PID_SetTunings(pid, pid->Kp, pid->Ki, pid->Kd);
}

void PID_Reset(PID_Controller_t *pid)
{
    if (!pid) return;
    pid->integral = 0.0f;
    pid->prev_error = 0.0f;
    pid->derivative = 0.0f;
    pid->p_term = 0.0f;
    pid->i_term = 0.0f;
    pid->d_term = 0.0f;
    pid->output = 0.0f;
}
