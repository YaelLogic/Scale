#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "hx711.h"

// --- הגדרות קבועות ---
static const char *TAG = "SCALE_SYSTEM";
static const gpio_num_t DOUT_PIN = GPIO_NUM_20;
static const gpio_num_t SCK_PIN  = GPIO_NUM_21;

static const int   WINDOW_SIZE      = 15;
static const float STABLE_THRESHOLD = 2.0f;
static const float CALIBRATION_VAL  = 200.15f;
static const float EMPTY_THRESHOLD  = 5.0f;
static const float SCALE_OFFSET = 1116254.0f;

// --- משתנים גלובליים ---
static hx711_t scale_device;
static float readings[15] = {0}; // תואם ל-WINDOW_SIZE
static int window_index = 0;

// פונקציה לסינון רעשים באמצעות ממוצע נע
static float get_filtered_weight(float new_val) {
    readings[window_index] = new_val;
    window_index = (window_index + 1) % WINDOW_SIZE;
    
    float sum = 0;
    for(int i = 0; i < WINDOW_SIZE; i++) sum += readings[i];
    return sum / WINDOW_SIZE;
}

// בדיקת יציבות המערכת
static bool is_scale_stable() {
    float min_val = readings[0], max_val = readings[0];
    for(int i = 1; i < WINDOW_SIZE; i++) {
        if(readings[i] < min_val) min_val = readings[i];
        if(readings[i] > max_val) max_val = readings[i];
    }
    return (max_val - min_val) < STABLE_THRESHOLD;
}

void weight_task(void *pvParameters) {
    hx711_config_t config = { .dout_pin = DOUT_PIN, .sck_pin = SCK_PIN, .gain = HX711_GAIN_A_128 };
    
    while (hx711_init(&scale_device, &config) != ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    // 1. נגדיר סקאלה 1.0 כדי לקבל נתונים גולמיים מהחיישן
    hx711_set_scale(&scale_device, 1.0f); 
    
    ESP_LOGI(TAG, "System initialized with OFFSET: %.0f", SCALE_OFFSET);
    
    while (1) {
        float raw_val = 0;
        // 2. קריאת ערך גולמי מהחיישן
        if (hx711_get_units(&scale_device, 1, &raw_val) == ESP_OK) {
            
            // 3. החישוב: נטו = (גולמי - אופסט) חלקי פקטור הכיול (4.6)
            float net_weight = (raw_val - SCALE_OFFSET) / CALIBRATION_VAL; 
            
            float filtered_weight = get_filtered_weight(net_weight);
            
            if (is_scale_stable()) {
                if (filtered_weight > EMPTY_THRESHOLD) { 
                    ESP_LOGW(TAG, "Product detected: %.1f g", filtered_weight);
                } else {
                    ESP_LOGI(TAG, "Scale is empty.");
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

extern "C" void app_main(void) {
    xTaskCreate(weight_task, "weight_task", 4096, NULL, 5, NULL);
}