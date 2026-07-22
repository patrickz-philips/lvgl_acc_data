#include "model.h"

#include "acc_data.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "lvgl.h"

static const char * TAG = "acc_data_model";
static const uint32_t MODEL_TIMER_PERIOD_MS = 20U;
static const UBaseType_t MODEL_EVENT_QUEUE_LEN = 16U;

typedef enum {
    MODEL_EVENT_TYPE_ACC_DATA = 0,
    MODEL_EVENT_TYPE_PMU_DATA,
    MODEL_EVENT_TYPE_BUTTON,
} model_event_type_t;

typedef struct {
    model_event_type_t type;
    union {
        acc_data_sample_t acc_data;
        pmu_power_data_t pmu_data;
        struct {
            model_button_source_t source;
            model_button_press_t press_type;
        } button;
    } data;
} model_event_t;

static QueueHandle_t s_event_queue;
static QueueHandle_t s_acc_queue;
static lv_timer_t * s_model_timer;
static pmu_power_data_t s_pmu_data;
static bool s_first_acc_sample_logged;

static bool model_enqueue_event(const model_event_t * event)
{
    if (event == NULL || s_event_queue == NULL) {
        return false;
    }

    if (xQueueSendToBack(s_event_queue, event, 0) != pdTRUE) {
        ESP_LOGW(TAG, "Model queue full, dropping event type %u", (unsigned int)event->type);
        return false;
    }

    return true;
}

static void model_apply_event(const model_event_t * event)
{
    if (event->type == MODEL_EVENT_TYPE_ACC_DATA) {
        acc_data_push_sample(event->data.acc_data.x, event->data.acc_data.y, event->data.acc_data.z);
        if (!s_first_acc_sample_logged) {
            ESP_LOGI(TAG, "Model applied first accelerometer sample: x=%d, y=%d, z=%d",
                     (int)event->data.acc_data.x,
                     (int)event->data.acc_data.y,
                     (int)event->data.acc_data.z);
            s_first_acc_sample_logged = true;
        }
    } else if (event->type == MODEL_EVENT_TYPE_PMU_DATA) {
        s_pmu_data = event->data.pmu_data;
        acc_data_set_battery_percent(s_pmu_data.bat_percent);
    } else if (event->type == MODEL_EVENT_TYPE_BUTTON) {
        if (event->data.button.source == MODEL_BUTTON_SOURCE_GPIO0) {
            acc_data_handle_boot_button();
        } else {
            ESP_LOGD(TAG, "Reserved button event: source=%u, press=%u",
                     (unsigned int)event->data.button.source,
                     (unsigned int)event->data.button.press_type);
        }
    }
}

static void model_timer_cb(lv_timer_t * timer)
{
    model_event_t event;
    acc_data_sample_t acc_data;
    (void)timer;

    if (s_acc_queue != NULL && xQueueReceive(s_acc_queue, &acc_data, 0) == pdTRUE) {
        event.type = MODEL_EVENT_TYPE_ACC_DATA;
        event.data.acc_data = acc_data;
        model_apply_event(&event);
    }

    while (s_event_queue != NULL && xQueueReceive(s_event_queue, &event, 0) == pdTRUE) {
        model_apply_event(&event);
    }
}

esp_err_t model_init(void)
{
    if (s_event_queue == NULL) {
        s_event_queue = xQueueCreate(MODEL_EVENT_QUEUE_LEN, sizeof(model_event_t));
        ESP_RETURN_ON_FALSE(s_event_queue != NULL, ESP_ERR_NO_MEM, TAG, "Failed to create model queue");
    }

    if (s_acc_queue == NULL) {
        s_acc_queue = xQueueCreate(1U, sizeof(acc_data_sample_t));
        ESP_RETURN_ON_FALSE(s_acc_queue != NULL, ESP_ERR_NO_MEM, TAG, "Failed to create accelerometer queue");
    }

    if (s_model_timer == NULL) {
        s_model_timer = lv_timer_create(model_timer_cb, MODEL_TIMER_PERIOD_MS, NULL);
        ESP_RETURN_ON_FALSE(s_model_timer != NULL, ESP_ERR_NO_MEM, TAG, "Failed to create model timer");
    }

    lv_timer_ready(s_model_timer);
    return ESP_OK;
}

bool model_post_acc_data(const acc_data_sample_t * sample)
{
    if (sample == NULL || s_acc_queue == NULL) {
        return false;
    }

    return xQueueOverwrite(s_acc_queue, sample) == pdTRUE;
}

bool model_post_pmu_data(const pmu_power_data_t * data)
{
    model_event_t event = {0};
    if (data == NULL) {
        return false;
    }

    event.type = MODEL_EVENT_TYPE_PMU_DATA;
    event.data.pmu_data = *data;
    return model_enqueue_event(&event);
}

bool model_post_button_event(model_button_source_t source, model_button_press_t press_type)
{
    model_event_t event = {0};

    event.type = MODEL_EVENT_TYPE_BUTTON;
    event.data.button.source = source;
    event.data.button.press_type = press_type;
    return model_enqueue_event(&event);
}