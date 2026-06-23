#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "st7036.h" 

#define I2C_MASTER_SCL_IO           22
#define I2C_MASTER_SDA_IO           21
#define I2C_MASTER_NUM              I2C_NUM_0
#define I2C_MASTER_FREQ_HZ          100000
#define I2C_MASTER_TX_BUF_DISABLE   0
#define I2C_MASTER_RX_BUF_DISABLE   0
#define LCD_I2C_ADDRESS             0x3C

static esp_err_t i2c_master_init(void)
{
    int i2c_master_port = I2C_MASTER_NUM;
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    esp_err_t err = i2c_param_config(i2c_master_port, &conf);
    if (err != ESP_OK) {
        return err;
    }
    return i2c_driver_install(i2c_master_port, conf.mode, I2C_MASTER_RX_BUF_DISABLE, I2C_MASTER_TX_BUF_DISABLE, 0);
}

void app_main(void)
{
    ESP_ERROR_CHECK(i2c_master_init());
    printf("I2C initialisé avec succès.\n");

    st7036_handle_t lcd_handle = st7036_init(I2C_MASTER_NUM, LCD_I2C_ADDRESS);
    
    if (lcd_handle == NULL) {
        printf("Erreur : Impossible d'initialiser l'écran ST7036.\n");
        return;
    }

    st7036_set_contrast(lcd_handle, 8);
    st7036_clear(lcd_handle);

    st7036_set_cursor(lcd_handle, 0, 1); 
    st7036_print_str(lcd_handle, "Hello GitHub!");

    int counter = 0;
    char buffer[17];

    while (1) {
        snprintf(buffer, sizeof(buffer), "Uptime: %d s   ", counter);
        st7036_set_cursor(lcd_handle, 1, 0);
        st7036_print_str(lcd_handle, buffer);
        
        counter++;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}