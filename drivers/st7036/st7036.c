#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "st7036.h"

static const char *TAG = "ST7036";

// Constantes de commandes LCD
#define DISP_CMD         0x00
#define RAM_WRITE_CMD    0x40
#define CLEAR_DISP_CMD   0x01
#define HOME_CMD         0x02
#define SET_DDRAM_CMD    0x80
#define CONTRAST_CMD     0x70
#define FUNC_SET_TBL0    0x38
#define FUNC_SET_TBL1    0x39

// Masques pour le contrôle de l'affichage (Commande 0x08 de base)
#define DISP_CTRL_BASE   0x08
#define DISP_ON_BIT      (1 << 2)
#define CURSOR_ON_BIT    (1 << 1)
#define BLINK_ON_BIT     (1 << 0)

// Adresses mémoire en fonction de la ligne (Pour 1, 2 ou 3 lignes)
static const uint8_t dram_dispAddr[][3] = {
   { 0x00, 0x00, 0x00 },  // 1 ligne
   { 0x00, 0x40, 0x00 },  // 2 lignes
   { 0x00, 0x10, 0x20 }   // 3 lignes
};

/* -------------------------------------------------------------------------
 * Structure interne (L'implémentation de notre Handle opaque)
 * ------------------------------------------------------------------------- */
struct st7036_t {
    i2c_master_dev_handle_t i2c_dev; // Handle du périphérique I2C
    uint8_t num_lines;
    uint8_t num_col;
    int32_t backlight_pin;
    uint8_t display_control;         // Garde en mémoire l'état (Allumé, Curseur, Clignotement)
};

/* -------------------------------------------------------------------------
 * Fonctions Privées (Mécanique interne)
 * ------------------------------------------------------------------------- */
static esp_err_t send_cmd(st7036_handle_t handle, uint8_t cmd) {
    uint8_t buffer[2] = { DISP_CMD, cmd };
    // Timeout de -1 signifie qu'on attend indéfiniment (laisse le driver I2C gérer)
    return i2c_master_transmit(handle->i2c_dev, buffer, 2, -1);
}

static esp_err_t send_data(st7036_handle_t handle, uint8_t data) {
    uint8_t buffer[2] = { RAM_WRITE_CMD, data };
    return i2c_master_transmit(handle->i2c_dev, buffer, 2, -1);
}

/* -------------------------------------------------------------------------
 * Implémentation de l'API Publique
 * ------------------------------------------------------------------------- */

esp_err_t st7036_create(const st7036_config_t *config, st7036_handle_t *handle) {
    if (!config || !handle) return ESP_ERR_INVALID_ARG;

    // 1. Allouer la mémoire pour notre objet
    st7036_handle_t dev = calloc(1, sizeof(struct st7036_t));
    if (!dev) return ESP_ERR_NO_MEM;

    dev->num_lines = config->num_lines;
    dev->num_col = config->num_col;
    dev->backlight_pin = config->backlight_pin;
    dev->display_control = DISP_CTRL_BASE | DISP_ON_BIT; // Par défaut : Allumé, pas de curseur

    // 2. Ajouter l'écran sur le bus I2C (API v5)
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = config->dev_addr,
        .scl_speed_hz = 100000, // 100 kHz standard
    };
    esp_err_t err = i2c_master_bus_add_device(config->bus, &dev_cfg, &dev->i2c_dev);
    if (err != ESP_OK) {
        free(dev);
        return err;
    }

    // 3. Séquence d'initialisation magique du ST7036
    send_cmd(dev, FUNC_SET_TBL0);
    vTaskDelay(pdMS_TO_TICKS(10)); // Remplace le delay(10) d'Arduino
    send_cmd(dev, FUNC_SET_TBL1);
    vTaskDelay(pdMS_TO_TICKS(10));
    
    send_cmd(dev, 0x14); // Set BIAS
    send_cmd(dev, 0x73); // Contrast low
    send_cmd(dev, 0x5E); // ICON, Booster, Contrast high
    send_cmd(dev, 0x6D); // Follower
    
    send_cmd(dev, dev->display_control); // Display ON
    send_cmd(dev, CLEAR_DISP_CMD);       // Clear
    vTaskDelay(pdMS_TO_TICKS(2));        // Clear prend un peu de temps
    send_cmd(dev, 0x06); // Entry mode set

    // 4. Configuration du rétroéclairage (GPIO simple pour l'instant)
    if (dev->backlight_pin >= 0) {
        gpio_config_t io_conf = {
            .pin_bit_mask = (1ULL << dev->backlight_pin),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = 0,
            .pull_down_en = 0,
            .intr_type = GPIO_INTR_DISABLE
        };
        gpio_config(&io_conf);
        gpio_set_level(dev->backlight_pin, 1); // Allumé par défaut
    }

    *handle = dev;
    ESP_LOGI(TAG, "ST7036 initialisé avec succès");
    return ESP_OK;
}

esp_err_t st7036_delete(st7036_handle_t handle) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    esp_err_t err = i2c_master_bus_rm_device(handle->i2c_dev);
    free(handle);
    return err;
}

esp_err_t st7036_clear(st7036_handle_t handle) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    esp_err_t err = send_cmd(handle, CLEAR_DISP_CMD);
    vTaskDelay(pdMS_TO_TICKS(2)); // Toujours attendre un peu après un clear
    return err;
}

esp_err_t st7036_home(st7036_handle_t handle) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    esp_err_t err = send_cmd(handle, HOME_CMD);
    vTaskDelay(pdMS_TO_TICKS(2));
    return err;
}

esp_err_t st7036_set_cursor(st7036_handle_t handle, uint8_t line_num, uint8_t col) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    if (line_num >= handle->num_lines) line_num = handle->num_lines - 1;
    
    uint8_t base = dram_dispAddr[handle->num_lines - 1][line_num];
    return send_cmd(handle, SET_DDRAM_CMD + base + col);
}

esp_err_t st7036_print_char(st7036_handle_t handle, char c) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    if (c == '\n') {
        // Optionnel: Gérer le retour à la ligne de base, ici on force ligne 1 col 0 comme l'original
        return st7036_set_cursor(handle, 1, 0); 
    }
    return send_data(handle, (uint8_t)c);
}

esp_err_t st7036_print_str(st7036_handle_t handle, const char *str) {
    if (!handle || !str) return ESP_ERR_INVALID_ARG;
    
    esp_err_t err = ESP_OK;
    while (*str) {
        err = st7036_print_char(handle, *str);
        if (err != ESP_OK) break;
        str++;
    }
    return err;
}

esp_err_t st7036_display_on(st7036_handle_t handle, bool on) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    if (on) handle->display_control |= DISP_ON_BIT;
    else    handle->display_control &= ~DISP_ON_BIT;
    
    return send_cmd(handle, handle->display_control);
}

esp_err_t st7036_set_cursor_mode(st7036_handle_t handle, bool visible, bool blink) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    
    if (visible) handle->display_control |= CURSOR_ON_BIT;
    else         handle->display_control &= ~CURSOR_ON_BIT;
    
    if (blink) handle->display_control |= BLINK_ON_BIT;
    else       handle->display_control &= ~BLINK_ON_BIT;
    
    return send_cmd(handle, handle->display_control);
}

esp_err_t st7036_set_contrast(st7036_handle_t handle, uint8_t contrast) {
    if (!handle) return ESP_ERR_INVALID_ARG;
    // Limite le contraste entre 0 et 15
    if (contrast > 15) contrast = 15;
    return send_cmd(handle, CONTRAST_CMD + contrast);
}

esp_err_t st7036_set_backlight(st7036_handle_t handle, uint8_t brightness) {
    if (!handle || handle->backlight_pin < 0) return ESP_ERR_INVALID_STATE;
    
    // Pour simplifier dans un premier temps, on fait du ON/OFF classique sur le GPIO.
    // Si tu as besoin d'un vrai réglage d'intensité, il faudra remplacer ceci par le driver LEDC.
    gpio_set_level(handle->backlight_pin, (brightness > 0) ? 1 : 0);
    return ESP_OK;
}