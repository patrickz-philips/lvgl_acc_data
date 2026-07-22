#ifndef ACC_DATA_H
#define ACC_DATA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ACC_DATA_SCREEN_WIDTH  410
#define ACC_DATA_SCREEN_HEIGHT 502
#define ACC_DATA_DISPLAY_PERIOD_MS 20U

void acc_data_ui_init(void);

/* Call from the LVGL thread once per display period. Values are raw 16-bit LSB. */
void acc_data_push_sample(int16_t x, int16_t y, int16_t z);
void acc_data_set_battery_percent(uint8_t percent);
void acc_data_handle_boot_button(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* ACC_DATA_H */