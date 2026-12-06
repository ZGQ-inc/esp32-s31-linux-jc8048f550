// SPDX-License-Identifier: BSD-2-Clause

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "display.h"
#include "loader.h"

#define JC8048F550_LCD_BL_GPIO     17
#define JC8048F550_TOUCH_RST_GPIO  60

static const char *TAG = "jc8048f550";

void board_start_display(void)
{
    /*
     * Keep the backlight off until the panel is scanning a cleared framebuffer,
     * and pulse TOUCH_RST while TOUCH_INT is strapped low so GT911 latches
     * 7-bit I2C address 0x5d.
     */
    const gpio_config_t bl_cfg = {
        .pin_bit_mask = 1ULL << JC8048F550_LCD_BL_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&bl_cfg);
    gpio_set_level(JC8048F550_LCD_BL_GPIO, 0);

    const gpio_config_t rst_cfg = {
        .pin_bit_mask = 1ULL << JC8048F550_TOUCH_RST_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&rst_cfg);
    gpio_set_level(JC8048F550_TOUCH_RST_GPIO, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level(JC8048F550_TOUCH_RST_GPIO, 1);
    vTaskDelay(pdMS_TO_TICKS(10));

    if (!display_init()) {
        ESP_LOGW(TAG, "continuing without display");
        return;
    }

    gpio_set_level(JC8048F550_LCD_BL_GPIO, 1);
}
