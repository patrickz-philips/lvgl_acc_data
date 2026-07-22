#ifndef ACC_DATA_H
#define ACC_DATA_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ACC_DATA_SCREEN_WIDTH  410
#define ACC_DATA_SCREEN_HEIGHT 502
#define ACC_DATA_DISPLAY_PERIOD_MS 20U

typedef enum {
	ACC_DATA_RECORD_ACTION_NONE = 0,
	ACC_DATA_RECORD_ACTION_START,
	ACC_DATA_RECORD_ACTION_STOP,
} acc_data_record_action_t;

void acc_data_ui_init(void);

/* Call from the LVGL thread once per display period. Values are raw 16-bit LSB. */
void acc_data_push_sample(int16_t x, int16_t y, int16_t z);
void acc_data_set_battery_percent(uint8_t percent);
acc_data_record_action_t acc_data_handle_boot_button(void);
void acc_data_set_save_finished(bool success);
void acc_data_set_sdcard_missing(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* ACC_DATA_H */