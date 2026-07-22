#ifndef ACC_DATA_MODEL_H
#define ACC_DATA_MODEL_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "pmu_power.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} acc_data_sample_t;

typedef enum {
    MODEL_BUTTON_SOURCE_GPIO0 = 0,
    MODEL_BUTTON_SOURCE_PWRON,
} model_button_source_t;

typedef enum {
    MODEL_BUTTON_PRESS_SHORT = 0,
    MODEL_BUTTON_PRESS_LONG,
} model_button_press_t;

esp_err_t model_init(void);
bool model_post_acc_data(const acc_data_sample_t * sample);
bool model_post_pmu_data(const pmu_power_data_t * data);
bool model_post_button_event(model_button_source_t source, model_button_press_t press_type);
bool model_post_sd_save_finished(bool success);
bool model_post_sdcard_missing(void);

#ifdef __cplusplus
}
#endif

#endif /* ACC_DATA_MODEL_H */