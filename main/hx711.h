#ifndef HX711_H
#define HX711_H

#include "driver/gpio.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    HX711_GAIN_A_128 = 1,
    HX711_GAIN_B_32  = 2,
    HX711_GAIN_A_64  = 3
} hx711_gain_t;

typedef struct {
    gpio_num_t dout_pin;
    gpio_num_t sck_pin;
    hx711_gain_t gain;
} hx711_config_t;

typedef struct {
    gpio_num_t dout_pin;
    gpio_num_t sck_pin;
    hx711_gain_t gain;
    float scale;
    int32_t offset;
} hx711_t;

esp_err_t hx711_init(hx711_t *dev, const hx711_config_t *config);
esp_err_t hx711_read_raw(hx711_t *dev, int32_t *raw_value);
esp_err_t hx711_tare(hx711_t *dev, size_t times);
void hx711_set_scale(hx711_t *dev, float scale);
esp_err_t hx711_get_units(hx711_t *dev, size_t times, float *weight);

#ifdef __cplusplus
}
#endif

#endif // HX711_H