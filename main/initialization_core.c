#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "driver/i2c.h"
#include "i2c_lcd_pcf8574.h"
#include "dht.h"

// I2C configuration
#define I2C_MASTER_SCL_IO 0        // GPIO number for I2C master clock
#define I2C_MASTER_SDA_IO 1        // GPIO number for I2C master data
#define I2C_MASTER_NUM I2C_NUM_0    // I2C port number for master dev
#define I2C_MASTER_FREQ_HZ 100000   // I2C master clock frequency
#define LCD_ADDR 0x27               // I2C address of the LCD
#define LCD_COLS 16                 // Number of columns in the LCD
#define LCD_ROWS 2                  // Number of rows in the LCD

// DHT sensor configuration
#define SENSOR_TYPE DHT_TYPE_DHT11
#define DHT_SENSOR_PIN 2

struct DHT_DATA_OUTPUT
{
    float temperature;
    float humidity;
};

uint8_t dotOff[] = {0b00000, 0b01110, 0b10001, 0b10001,
                  0b10001, 0b01110, 0b00000, 0b00000};
uint8_t dotOn[] = { 0b00000, 0b01110, 0b11111, 0b11111,
                 0b11111, 0b01110, 0b00000, 0b00000};

void i2c_master_init() {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_NUM, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0));
}

struct DHT_DATA_OUTPUT dht_test(void)
{
    struct DHT_DATA_OUTPUT data;
    float temperature, humidity;
    if (dht_read_float_data(SENSOR_TYPE, DHT_SENSOR_PIN, &humidity, &temperature) == ESP_OK)
    {
        data.temperature = temperature;
        data.humidity = humidity;
    }
    return data;
}

void app_main(void)
{
    struct DHT_DATA_OUTPUT data;
    vTaskDelay(pdMS_TO_TICKS(2000));
    ESP_LOGI("I2C", "Initializing I2C");
    i2c_master_init();

    i2c_lcd_pcf8574_handle_t lcd;
    ESP_LOGI("LCD", "Initializing LCD");
    lcd_init(&lcd, LCD_ADDR, I2C_MASTER_NUM);
    lcd_begin(&lcd, LCD_COLS, LCD_ROWS);
    ESP_LOGI("LCD", "LCD initialized");
    lcd_set_backlight(&lcd, 255);
    vTaskDelay(pdMS_TO_TICKS(2000));

    char humidity_str[16];
    char temperature_str[16];

    while (1)
    {
        data = dht_test();
        ESP_LOGI("DHT", "Humidity: %.1f%% Temp: %.1fC\n", data.humidity, data.temperature);
        snprintf(humidity_str, sizeof(humidity_str), "Humi: %.1f%%", data.humidity);
        snprintf(temperature_str, sizeof(temperature_str), "Temp: %.1fC", data.temperature);
        lcd_set_cursor(&lcd, 0, 0);
        lcd_print(&lcd, humidity_str);
        lcd_set_cursor(&lcd, 0, 1);
        lcd_print(&lcd, temperature_str);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}