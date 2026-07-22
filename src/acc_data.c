/**
 * @file acc_data.c
 */

#include "acc_data.h"

#include "lvgl/lvgl.h"

#define ACC_DATA_WINDOW_MS       2500U
#define ACC_DATA_POINT_COUNT     (ACC_DATA_WINDOW_MS / ACC_DATA_SAMPLE_PERIOD_MS)
#define ACC_DATA_AXIS_MIN        (-32768)
#define ACC_DATA_AXIS_MAX        32767

typedef struct {
    lv_obj_t * chart;
    lv_obj_t * x_value;
    lv_obj_t * y_value;
    lv_obj_t * z_value;
    lv_chart_series_t * x_series;
    lv_chart_series_t * y_series;
    lv_chart_series_t * z_series;
} acc_data_ctx_t;

static acc_data_ctx_t g_ctx;

static void set_text_style(lv_obj_t * obj, const lv_font_t * font, lv_color_t color)
{
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, color, 0);
}

static lv_obj_t * create_value(lv_obj_t * parent, const char * axis, lv_color_t color)
{
    lv_obj_t * container = lv_obj_create(parent);
    lv_obj_remove_style_all(container);
    lv_obj_set_size(container, 112, 44);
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

static int16_t triangle_wave(uint16_t phase, int32_t amplitude, int32_t offset)
{
    int32_t value = phase < 100U ? (int32_t)phase : (int32_t)(200U - phase);
    value = ((value * 2) - 100) * amplitude / 100 + offset;
    return (int16_t)value;
}

static void simulator_timer_cb(lv_timer_t * timer)
{
    static uint16_t phase;
    (void)timer;

    int16_t x = triangle_wave(phase, 15000, 0);
    int16_t y = triangle_wave((uint16_t)((phase + 50U) % 200U), 11000, 2000);
    int16_t z = triangle_wave((uint16_t)((phase + 110U) % 200U), 7000, 16000);
    acc_data_push_sample(x, y, z);
    phase = (uint16_t)((phase + 1U) % 200U);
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

void acc_data_ui_init(void)
{
    lv_obj_t * screen = lv_screen_active();
    lv_obj_clean(screen);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x101418), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    lv_obj_t * title = lv_label_create(screen);
    lv_label_set_text(title, "ACCELEROMETER");
    set_text_style(title, &lv_font_montserrat_20, lv_color_hex(0xF4F7FA));
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 18, 16);

    lv_obj_t * unit = lv_label_create(screen);
    lv_label_set_text(unit, "RAW / LSB");
    set_text_style(unit, &lv_font_montserrat_12, lv_color_hex(0x8793A1));
    lv_obj_align(unit, LV_ALIGN_TOP_RIGHT, -18, 22);

    lv_obj_t * values = lv_obj_create(screen);
    lv_obj_remove_style_all(values);
    lv_obj_set_size(values, 374, 48);
    lv_obj_align(values, LV_ALIGN_TOP_MID, 0, 51);
    lv_obj_set_flex_flow(values, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(values, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    g_ctx.x_value = create_value(values, "X", lv_color_hex(0xFF4D55));
    g_ctx.y_value = create_value(values, "Y", lv_color_hex(0x46D17A));
    g_ctx.z_value = create_value(values, "Z", lv_color_hex(0x4295FF));

    g_ctx.chart = lv_chart_create(screen);
    lv_obj_set_size(g_ctx.chart, 326, 326);
    lv_obj_align(g_ctx.chart, LV_ALIGN_TOP_RIGHT, -14, 112);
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

    create_axis_label(screen, "32767", LV_ALIGN_TOP_LEFT, 3, 109);
    create_axis_label(screen, "0", LV_ALIGN_TOP_LEFT, 34, 267);
    create_axis_label(screen, "-32768", LV_ALIGN_TOP_LEFT, 0, 425);

    static const char * time_labels[] = {"0", "500", "1000", "1500", "2000", "2500"};
    for(uint32_t index = 0; index < 6U; index++) {
        lv_obj_t * label = lv_label_create(screen);
        lv_label_set_text(label, time_labels[index]);
        set_text_style(label, &lv_font_montserrat_12, lv_color_hex(0x8793A1));
        lv_obj_set_width(label, 44);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_pos(label, 57 + (int32_t)(index * 63U), 444);
    }

    lv_obj_t * time_unit = lv_label_create(screen);
    lv_label_set_text(time_unit, "TIME / ms");
    set_text_style(time_unit, &lv_font_montserrat_12, lv_color_hex(0x8793A1));
    lv_obj_align(time_unit, LV_ALIGN_BOTTOM_MID, 23, -14);

    lv_timer_create(simulator_timer_cb, ACC_DATA_SAMPLE_PERIOD_MS, NULL);
}