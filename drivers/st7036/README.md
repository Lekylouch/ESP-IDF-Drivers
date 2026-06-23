# ST7036 Driver for ESP-IDF v5

Driver C pour afficheurs LCD I2C basés sur le contrôleur **ST7036**,
conçu pour ESP-IDF v5.x avec FreeRTOS.

Compatible avec :
- NHD-C0220BiZ-FSW-FBW-3V3M
- NHD-C0220BiZ-FS(RGB)-FBW-3VM
- EA DOG series (avec ST7036i)

---

## Prérequis

- **ESP-IDF v5.0** ou supérieur
- Un afficheur LCD I2C avec contrôleur ST7036
- Le bus I2C déjà initialisé dans ton projet (`i2c_master_bus_handle_t`)

---

## Installation

### En tant que composant ESP-IDF

Clone le repo dans le dossier `components/` de ton projet :

```bash
cd your_project/components
git clone https://github.com/Lekylouch/st7036-driver-ESP-IDF.git st7036
```

Dans ton `CMakeLists.txt` principal, assure-toi que `components/` est bien
inclus (c'est le comportement par défaut d'ESP-IDF).

---

## Utilisation rapide

### 1. Inclure le header

```c
#include "st7036.h"
```

### 2. Initialiser le bus I2C (API v5)

```c
#include "driver/i2c_master.h"

i2c_master_bus_config_t bus_cfg = {
    .i2c_port        = I2C_NUM_0,
    .sda_io_num      = GPIO_NUM_21,
    .scl_io_num      = GPIO_NUM_22,
    .clk_source      = I2C_CLK_SRC_DEFAULT,
    .glitch_ignore_cnt = 7,
};

i2c_master_bus_handle_t bus;
ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));
```

### 3. Créer et initialiser l'écran

```c
st7036_handle_t lcd;

st7036_config_t lcd_cfg = {
    .bus          = bus,
    .dev_addr     = 0x3E,   // Adresse I2C de l'écran (0x3C, 0x3D ou 0x3E)
    .num_lines    = 2,       // Nombre de lignes
    .num_col      = 16,      // Nombre de colonnes
    .backlight_pin = 4,      // GPIO pour le rétroéclairage (-1 si non utilisé)
};

ESP_ERROR_CHECK(st7036_create(&lcd_cfg, &lcd));
```

### 4. Afficher du texte

```c
// Positionner le curseur et afficher
st7036_set_cursor(lcd, 0, 0);            // Ligne 0, colonne 0
st7036_print_str(lcd, "Hello World!");

st7036_set_cursor(lcd, 1, 0);            // Ligne 1, colonne 0
st7036_print_str(lcd, "ESP-IDF v5");
```

### 5. Libérer les ressources

```c
st7036_delete(lcd);
```

---

## Exemple complet

```c
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "st7036.h"

void app_main(void)
{
    // 1. Init bus I2C
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port          = I2C_NUM_0,
        .sda_io_num        = GPIO_NUM_21,
        .scl_io_num        = GPIO_NUM_22,
        .clk_source        = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));

    // 2. Init écran
    st7036_handle_t lcd;
    st7036_config_t cfg = {
        .bus           = bus,
        .dev_addr      = 0x3E,
        .num_lines     = 2,
        .num_col       = 16,
        .backlight_pin = 4,
    };
    ESP_ERROR_CHECK(st7036_create(&cfg, &lcd));

    // 3. Affichage
    int counter = 0;
    char buffer;

    while (1) {
        st7036_clear(lcd);

        st7036_set_cursor(lcd, 0, 0);
        st7036_print_str(lcd, "Compteur:");

        st7036_set_cursor(lcd, 1, 0);
        snprintf(buffer, sizeof(buffer), "[%d]", counter++);
        st7036_print_str(lcd, buffer);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
```

---

## Référence API

### Initialisation

| Fonction | Description |
|---|---|
| `st7036_create(config, handle)` | Crée et initialise l'écran. Retourne `ESP_OK` si succès. |
| `st7036_delete(handle)` | Libère la mémoire et détache du bus I2C. |

### Affichage

| Fonction | Description |
|---|---|
| `st7036_clear(handle)` | Efface l'écran et replace le curseur en (0, 0). |
| `st7036_home(handle)` | Replace le curseur en (0, 0) sans effacer. |
| `st7036_set_cursor(handle, line, col)` | Positionne le curseur (ligne et colonne, à partir de 0). |
| `st7036_print_str(handle, str)` | Affiche une chaîne à la position courante du curseur. |
| `st7036_print_char(handle, c)` | Affiche un seul caractère. `'\n'` force le passage à la ligne 1. |

### Apparence et hardware

| Fonction | Description |
|---|---|
| `st7036_display_on(handle, true/false)` | Allume ou éteint l'affichage (veille). |
| `st7036_set_cursor_mode(handle, visible, blink)` | Active/désactive la visibilité et le clignotement du curseur. |
| `st7036_set_contrast(handle, 0–15)` | Règle le contraste électronique du LCD. |
| `st7036_set_backlight(handle, 0–255)` | Allume (>0) ou éteint (0) le rétroéclairage GPIO. |
| `st7036_load_custom_char(handle, 0–7, rows[8])` | Charge un caractère custom (5x8 pixels) en CGRAM. |

---

## Caractères personnalisés

Tu peux définir jusqu'à **8 caractères custom** (emplacements 0 à 7).
Chaque caractère est décrit par un tableau de 8 octets (une ligne de pixels par octet, 5 bits utiles).

```c
// Exemple : symbole "degré" °
const uint8_t degree_char = {
    0b00110,
    0b01001,
    0b01001,
    0b00110,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
};

st7036_load_custom_char(lcd, 0, degree_char); // Chargé en emplacement 0

st7036_set_cursor(lcd, 0, 0);
st7036_print_char(lcd, 0);                    // Affiche le caractère custom 0
```

---

## Notes importantes

- Le rétroéclairage est pour l'instant géré en **ON/OFF simple** (GPIO).
  Pour un vrai réglage PWM progressif, il faudra utiliser le **driver LEDC** d'ESP-IDF.
- L'adresse I2C par défaut du ST7036 est souvent `0x3E`, mais vérifie le
  datasheet de ton écran (certains utilisent `0x3C` ou `0x3D`).
- Toutes les fonctions retournent un `esp_err_t`. Utilise `ESP_ERROR_CHECK()`
  ou vérifie le retour pour un code robuste.

---

## Licence

Ce driver est fourni tel quel, sans garantie.
