#include "hx711.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rom/ets_sys.h"

esp_err_t hx711_init(hx711_t *dev, const hx711_config_t *config) {
    dev->dout_pin = config->dout_pin;
    dev->sck_pin = config->sck_pin;
    dev->gain = config->gain;
    dev->scale = 1.0f;
    dev->offset = 0;

    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << dev->sck_pin),
        .pull_down_en = 0,
        .pull_up_en = 0
    };
    gpio_config(&io_conf);

    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << dev->dout_pin);
    io_conf.pull_up_en = 1;
    gpio_config(&io_conf);

    gpio_set_level(dev->sck_pin, 0);
    return ESP_OK;
}

esp_err_t hx711_read_raw(hx711_t *dev, int32_t *raw_value) {
    // המתנה שהחיישן יהיה מוכן (DOUT יורד ל-0)
    for (int i = 0; i < 100; i++) {
        if (gpio_get_level(dev->dout_pin) == 0) break;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (gpio_get_level(dev->dout_pin) == 1) return ESP_ERR_TIMEOUT;

    int32_t value = 0;
    for (int i = 0; i < 24; i++) {
        gpio_set_level(dev->sck_pin, 1);
        ets_delay_us(1);
        value = (value << 1) | gpio_get_level(dev->dout_pin);
        gpio_set_level(dev->sck_pin, 0);
        ets_delay_us(1);
    }

    // פולסים נוספים לקביעת ה-Gain לפעם הבאה
    for (int i = 0; i < (int)dev->gain; i++) {
        gpio_set_level(dev->sck_pin, 1);
        ets_delay_us(1);
        gpio_set_level(dev->sck_pin, 0);
        ets_delay_us(1);
    }

    if (value & 0x800000) value |= 0xFF000000; // סימן משלים ל-2
    *raw_value = value;
    return ESP_OK;
}

esp_err_t hx711_tare(hx711_t *dev, size_t times) {
    int64_t sum = 0;
    int32_t raw = 0;
    for (size_t i = 0; i < times; i++) {
        if (hx711_read_raw(dev, &raw) != ESP_OK) return ESP_FAIL;
        sum += raw;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    dev->offset = sum / times;
    return ESP_OK;
}

void hx711_set_scale(hx711_t *dev, float scale) {
    dev->scale = scale;
}

esp_err_t hx711_get_units(hx711_t *dev, size_t times, float *weight) {
    int64_t sum = 0;
    int32_t raw = 0;
    for (size_t i = 0; i < times; i++) {
        if (hx711_read_raw(dev, &raw) != ESP_OK) return ESP_FAIL;
        sum += raw;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    int32_t avg = sum / times;
    *weight = (float)(avg - dev->offset) / dev->scale;
    return ESP_OK;
}