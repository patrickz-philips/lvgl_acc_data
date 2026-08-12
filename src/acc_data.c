/**
 * @file acc_data.c
 */

#include "acc_data.h"

#include "lvgl.h"

#define ACC_DATA_WINDOW_MS       2500U
#define ACC_DATA_POINT_COUNT     (ACC_DATA_WINDOW_MS / ACC_DATA_DISPLAY_PERIOD_MS)
#define ACC_DATA_AXIS_MIN        (-32768)
#define ACC_DATA_AXIS_MAX        32767
#define STOPWATCH_UPDATE_MS      100U
#define STOPWATCH_BLINK_MS       500U

typedef enum {
    STOPWATCH_READY = 0,
    STOPWATCH_RUNNING,
    STOPWATCH_STOPPED,
} stopwatch_state_t;

typedef struct {
    lv_obj_t * chart;
    lv_obj_t * x_value;
    lv_obj_t * y_value;
    lv_obj_t * z_value;
    lv_obj_t * battery_label;
    lv_obj_t * stopwatch_label;
    lv_obj_t * save_status_label;
    lv_obj_t * stopwatch_indicator;
    lv_timer_t * stopwatch_timer;
    lv_chart_series_t * x_series;
    lv_chart_series_t * y_series;
    lv_chart_series_t * z_series;
    stopwatch_state_t stopwatch_state;
    uint32_t stopwatch_start_tick;
    uint32_t stopwatch_elapsed_ms;
} acc_data_ctx_t;

static acc_data_ctx_t g_ctx;

static void set_text_style(lv_obj_t * obj, const lv_font_t * font, lv_color_t color)
{
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, color, 0);
}

static lv_obj_t * create_value(lv_obj_t * parent, const char * axis, lv_color_t color, int32_t width)
{
    lv_obj_t * container = lv_obj_create(parent);
    lv_obj_remove_style_all(container);
    lv_obj_set_size(container, width, 44);
    lv_obj_set_flex_flow(container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(container, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t * axis_label = lv_label_create(container);
    lv_label_set_text(axis_label, axis);
    set_text_style(axis_label, &lv_font_montserrat_14, color);

    lv_obj_t * value_label = lv_label_create(container);
    lv_label_set_text(value_label, "0");
    set_text_style(value_label, &lv_font_montserrat_16, lv_color_hex(0xF4F7FA));
    return value_label;
}

static lv_obj_t * create_axis_label(lv_obj_t * parent, const char * text, lv_align_t align, int32_t x, int32_t y)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_label_set_text(label, text);
    set_text_style(label, &lv_font_montserrat_12, lv_color_hex(0x8793A1));
    lv_obj_align(label, align, x, y);
    return label;
}

static void stopwatch_update(uint32_t elapsed_ms)
{
    const uint32_t total_seconds = elapsed_ms / 1000U;
    const uint32_t minutes = total_seconds / 60U;
    const uint32_t seconds = total_seconds % 60U;
    lv_label_set_text_fmt(g_ctx.stopwatch_label, "%02lu:%02lu",
                          (unsigned long)minutes, (unsigned long)seconds);
}

static void stopwatch_timer_cb(lv_timer_t * timer)
{
    (void)timer;

    if(g_ctx.stopwatch_state != STOPWATCH_RUNNING) {
        return;
    }

    const uint32_t elapsed_ms = lv_tick_elaps(g_ctx.stopwatch_start_tick);
    stopwatch_update(elapsed_ms);

    if(((elapsed_ms / STOPWATCH_BLINK_MS) % 2U) == 0U) {
        lv_obj_clear_flag(g_ctx.stopwatch_indicator, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(g_ctx.stopwatch_indicator, LV_OBJ_FLAG_HIDDEN);
    }
}

void acc_data_push_sample(int16_t x, int16_t y, int16_t z)
{
    if(g_ctx.chart == NULL) {
        return;
    }

    lv_chart_set_next_value(g_ctx.chart, g_ctx.x_series, x);
    lv_chart_set_next_value(g_ctx.chart, g_ctx.y_series, y);
    lv_chart_set_next_value(g_ctx.chart, g_ctx.z_series, z);
    lv_label_set_text_fmt(g_ctx.x_value, "%d", (int)x);
    lv_label_set_text_fmt(g_ctx.y_value, "%d", (int)y);
    lv_label_set_text_fmt(g_ctx.z_value, "%d", (int)z);
}

void acc_data_set_battery_percent(uint8_t percent)
{
    if(g_ctx.battery_label == NULL) {
        return;
    }

    lv_label_set_text_fmt(g_ctx.battery_label, "%u%%", (unsigned int)percent);
}

acc_data_record_action_t acc_data_handle_boot_button(void)
{
    if(g_ctx.stopwatch_label == NULL || g_ctx.stopwatch_indicator == NULL) {
        return ACC_DATA_RECORD_ACTION_NONE;
    }

    if(g_ctx.stopwatch_state == STOPWATCH_READY) {
        g_ctx.stopwatch_start_tick = lv_tick_get();
        g_ctx.stopwatch_state = STOPWATCH_RUNNING;
        stopwatch_update(0U);
        lv_obj_clear_flag(g_ctx.stopwatch_indicator, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(g_ctx.save_status_label, LV_OBJ_FLAG_HIDDEN);
        return ACC_DATA_RECORD_ACTION_START;
    } else if(g_ctx.stopwatch_state == STOPWATCH_RUNNING) {
        g_ctx.stopwatch_elapsed_ms = lv_tick_elaps(g_ctx.stopwatch_start_tick);
        g_ctx.stopwatch_state = STOPWATCH_STOPPED;
        stopwatch_update(g_ctx.stopwatch_elapsed_ms);
        lv_obj_add_flag(g_ctx.stopwatch_indicator, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(g_ctx.save_status_label, "saving");
        lv_obj_clear_flag(g_ctx.save_status_label, LV_OBJ_FLAG_HIDDEN);
        return ACC_DATA_RECORD_ACTION_STOP;
    }

    return ACC_DATA_RECORD_ACTION_NONE;
}

void acc_data_set_save_finished(bool success)
{
    if(g_ctx.save_status_label == NULL) {
        return;
    }

    lv_label_set_text(g_ctx.save_status_label, success ? "finish" : "error");
    lv_obj_clear_flag(g_ctx.save_status_label, LV_OBJ_FLAG_HIDDEN);
    g_ctx.stopwatch_state = STOPWATCH_READY;
}

void acc_data_set_sdcard_missing(void)
{
    if(g_ctx.stopwatch_label == NULL || g_ctx.stopwatch_indicator == NULL ||
       g_ctx.save_status_label == NULL) {
        return;
    }

    if(g_ctx.stopwatch_state == STOPWATCH_RUNNING) {
        g_ctx.stopwatch_elapsed_ms = lv_tick_elaps(g_ctx.stopwatch_start_tick);
        stopwatch_update(g_ctx.stopwatch_elapsed_ms);
    }
    g_ctx.stopwatch_state = STOPWATCH_READY;
    lv_obj_add_flag(g_ctx.stopwatch_indicator, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(g_ctx.save_status_label, "sdcard x");
    lv_obj_clear_flag(g_ctx.save_status_label, LV_OBJ_FLAG_HIDDEN);
}

void acc_data_ui_init(void)
{
    lv_obj_t * screen = lv_screen_active();
    lv_display_t * display = lv_obj_get_display(screen);
    const int32_t display_width = lv_display_get_horizontal_resolution(display);
    const int32_t display_height = lv_display_get_vertical_resolution(display);
    const int32_t horizontal_margin = display_width / 22;
    const int32_t header_inset = display_width / 8;
    const int32_t values_width = display_width - (2 * horizontal_margin);
    const int32_t value_width = (values_width - 16) / 3;
    const int32_t chart_top = 112;
    const int32_t chart_left = horizontal_margin + 52;
    const int32_t chart_width = display_width - chart_left - horizontal_margin;
    const int32_t chart_height = display_height - chart_top - 52;

    lv_obj_clean(screen);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x101418), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    lv_obj_t * title = lv_label_create(screen);
    lv_label_set_text(title, "ACCELEROMETER");
    set_text_style(title, &lv_font_montserrat_20, lv_color_hex(0xF4F7FA));
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, header_inset, 16);

    g_ctx.battery_label = lv_label_create(screen);
    lv_label_set_text(g_ctx.battery_label, "0%");
    set_text_style(g_ctx.battery_label, &lv_font_montserrat_12, lv_color_hex(0x8793A1));
    lv_obj_align(g_ctx.battery_label, LV_ALIGN_TOP_RIGHT, -header_inset, 22);

    lv_obj_t * values = lv_obj_create(screen);
    lv_obj_remove_style_all(values);
    lv_obj_set_size(values, values_width, 48);
    lv_obj_align(values, LV_ALIGN_TOP_MID, 0, 51);
    lv_obj_set_flex_flow(values, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(values, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    g_ctx.x_value = create_value(values, "X", lv_color_hex(0xFF4D55), value_width);
    g_ctx.y_value = create_value(values, "Y", lv_color_hex(0x46D17A), value_width);
    g_ctx.z_value = create_value(values, "Z", lv_color_hex(0x4295FF), value_width);

    g_ctx.chart = lv_chart_create(screen);
    lv_obj_set_size(g_ctx.chart, chart_width, chart_height);
    lv_obj_set_pos(g_ctx.chart, chart_left, chart_top);
    lv_obj_set_style_bg_color(g_ctx.chart, lv_color_hex(0x171D23), 0);
    lv_obj_set_style_bg_opa(g_ctx.chart, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(g_ctx.chart, lv_color_hex(0x36404A), 0);
    lv_obj_set_style_border_width(g_ctx.chart, 1, 0);
    lv_obj_set_style_radius(g_ctx.chart, 2, 0);
    lv_obj_set_style_line_width(g_ctx.chart, 2, LV_PART_ITEMS);
    lv_obj_set_style_size(g_ctx.chart, 0, 0, LV_PART_INDICATOR);
    lv_obj_set_style_line_color(g_ctx.chart, lv_color_hex(0x313943), LV_PART_MAIN);
    lv_obj_set_style_line_opa(g_ctx.chart, LV_OPA_70, LV_PART_MAIN);
    lv_chart_set_type(g_ctx.chart, LV_CHART_TYPE_LINE);
    lv_chart_set_update_mode(g_ctx.chart, LV_CHART_UPDATE_MODE_SHIFT);
    lv_chart_set_point_count(g_ctx.chart, ACC_DATA_POINT_COUNT);
    lv_chart_set_axis_range(g_ctx.chart, LV_CHART_AXIS_PRIMARY_Y, ACC_DATA_AXIS_MIN, ACC_DATA_AXIS_MAX);
    lv_chart_set_div_line_count(g_ctx.chart, 4, 4);

    g_ctx.x_series = lv_chart_add_series(g_ctx.chart, lv_color_hex(0xFF4D55), LV_CHART_AXIS_PRIMARY_Y);
    g_ctx.y_series = lv_chart_add_series(g_ctx.chart, lv_color_hex(0x46D17A), LV_CHART_AXIS_PRIMARY_Y);
    g_ctx.z_series = lv_chart_add_series(g_ctx.chart, lv_color_hex(0x4295FF), LV_CHART_AXIS_PRIMARY_Y);

    create_axis_label(screen, "0", LV_ALIGN_TOP_LEFT, horizontal_margin, chart_top + (chart_height / 2) - 8);

    g_ctx.stopwatch_label = lv_label_create(screen);
    lv_label_set_text(g_ctx.stopwatch_label, "00:00");
    set_text_style(g_ctx.stopwatch_label, &lv_font_montserrat_16, lv_color_hex(0xF4F7FA));
    lv_obj_align(g_ctx.stopwatch_label, LV_ALIGN_BOTTOM_MID, 16, -13);

    g_ctx.save_status_label = lv_label_create(screen);
    lv_label_set_text(g_ctx.save_status_label, "saving");
    set_text_style(g_ctx.save_status_label, &lv_font_montserrat_12, lv_color_hex(0x8793A1));
    lv_obj_align_to(g_ctx.save_status_label, g_ctx.stopwatch_label, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_obj_add_flag(g_ctx.save_status_label, LV_OBJ_FLAG_HIDDEN);

    g_ctx.stopwatch_indicator = lv_obj_create(screen);
    lv_obj_remove_style_all(g_ctx.stopwatch_indicator);
    lv_obj_set_size(g_ctx.stopwatch_indicator, 8, 8);
    lv_obj_set_style_radius(g_ctx.stopwatch_indicator, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(g_ctx.stopwatch_indicator, lv_color_hex(0x46D17A), 0);
    lv_obj_set_style_bg_opa(g_ctx.stopwatch_indicator, LV_OPA_COVER, 0);
    lv_obj_align_to(g_ctx.stopwatch_indicator, g_ctx.stopwatch_label, LV_ALIGN_OUT_LEFT_MID, -7, 0);
    lv_obj_add_flag(g_ctx.stopwatch_indicator, LV_OBJ_FLAG_HIDDEN);

    g_ctx.stopwatch_state = STOPWATCH_READY;
    g_ctx.stopwatch_timer = lv_timer_create(stopwatch_timer_cb, STOPWATCH_UPDATE_MS, NULL);
}