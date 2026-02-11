
#include <zephyr/kernel.h>
#include <nrfx_pwm.h>
#include <hal/nrf_gpio.h>

#define COM_PIN      17 
#define SEG_1_PIN    12  
#define SEG_2_PIN    13  
#define SEG_3_PIN    14  
#define SEG_4_PIN    15  

static nrfx_pwm_t pwm_instance = NRFX_PWM_INSTANCE(0);
static nrf_pwm_values_common_t seq_values;
static nrf_pwm_sequence_t const seq = {
    .values.p_common = &seq_values,
    .length          = 1,
    .repeats         = 0,
    .end_delay       = 0
};

void update_com_voltage(uint16_t duty_cycle) {
    seq_values = duty_cycle;
    nrfx_pwm_simple_playback(&pwm_instance, &seq, 1, NRFX_PWM_FLAG_LOOP);
}

void set_all_segments(bool active) {
    nrf_gpio_pin_write(SEG_1_PIN, active);
    nrf_gpio_pin_write(SEG_2_PIN, active);
    nrf_gpio_pin_write(SEG_3_PIN, active);
    nrf_gpio_pin_write(SEG_4_PIN, active);
}

void main(void) {
    nrf_gpio_cfg_output(SEG_1_PIN);
    nrf_gpio_cfg_output(SEG_2_PIN);
    nrf_gpio_cfg_output(SEG_3_PIN);
    nrf_gpio_cfg_output(SEG_4_PIN);

    nrfx_pwm_config_t config = NRFX_PWM_DEFAULT_CONFIG(COM_PIN, 
                                                      NRF_PWM_PIN_NOT_CONNECTED, 
                                                      NRF_PWM_PIN_NOT_CONNECTED, 
                                                      NRF_PWM_PIN_NOT_CONNECTED);
    config.top_value = 1000; 
    config.base_clock = NRF_PWM_CLK_1MHz;
    nrfx_pwm_init(&pwm_instance, &config, NULL, NULL);

    while (1) {
        // STEP 1: Hard Pulse (0V COM, 3.3V SEG) for 400ms to drive color deep
        update_com_voltage(0); 
        set_all_segments(true);
        k_msleep(600);

        // STEP 2: Hold (Slightly higher COM to reduce stress) for 1600ms
        update_com_voltage(200); 
        k_msleep(2000);

        /* --- ACTION: CLEAR (Bleach) --- */
        // STEP 1: Hard Reverse Pulse (3.3V COM, 0V SEG) for 400ms to pull ions back
        update_com_voltage(1000); 
        set_all_segments(false);
        k_msleep(400);

        // STEP 2: Soft Clear (1.5V COM, 0V SEG) for 1600ms to finish bleaching
        update_com_voltage(454); 
        k_msleep(1600);

        /* --- ACTION: OFF (Neutral/Short) --- */
        // Short both sides to 0V to drain residual charge and stabilize color
        update_com_voltage(0); 
        set_all_segments(false);
        k_msleep(1000);
    }
}