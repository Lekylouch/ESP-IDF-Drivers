/*
 * st7036.h
 *
 * Driver ESP-IDF v5 pour afficheurs LCD I2C basés sur le contrôleur ST7036.
 * (Compatible NHD‐C0220BiZ, EA DOG, etc.)
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------
 * Types et Structures
 * ------------------------------------------------------------------------- */

/**
 * @brief Handle opaque pour le driver ST7036.
 * Cache les détails internes (adresse I2C, bus, timers) à l'utilisateur.
 */
typedef struct st7036_t* st7036_handle_t;

/**
 * @brief Structure de configuration de l'écran.
 * Permet de définir les caractéristiques matérielles lors de la création.
 */
typedef struct {
    i2c_master_bus_handle_t bus;   /*!< Handle du bus I2C (v5 API) */
    uint8_t dev_addr;              /*!< Adresse I2C (généralement 0x3C, 0x3D ou 0x3E) */
    uint8_t num_lines;             /*!< Nombre de lignes de l'écran (ex: 2 ou 3) */
    uint8_t num_col;               /*!< Nombre de colonnes (ex: 16 ou 20) */
    int32_t backlight_pin;         /*!< Broche GPIO pour le rétroéclairage PWM (-1 si non utilisé) */
} st7036_config_t;

/* -------------------------------------------------------------------------
 * Initialisation et Destruction
 * ------------------------------------------------------------------------- */

/**
 * @brief Alloue et initialise un nouvel écran ST7036 sur le bus I2C.
 * Envoie la séquence d'initialisation matérielle (Bias, Booster, Contraste).
 * * @param[in] config Pointeur vers la configuration matérielle.
 * @param[out] handle Pointeur pour récupérer le handle créé.
 * @return ESP_OK si succès, erreur sinon.
 */
esp_err_t st7036_create(const st7036_config_t *config, st7036_handle_t *handle);

/**
 * @brief Libère la mémoire et détache l'écran du bus I2C.
 */
esp_err_t st7036_delete(st7036_handle_t handle);


/* -------------------------------------------------------------------------
 * Fonctions d'Affichage et de Contrôle
 * ------------------------------------------------------------------------- */

/**
 * @brief Efface tout l'écran et ramène le curseur en 0,0.
 */
esp_err_t st7036_clear(st7036_handle_t handle);

/**
 * @brief Ramène le curseur en 0,0 sans effacer le texte.
 */
esp_err_t st7036_home(st7036_handle_t handle);

/**
 * @brief Place le curseur à une position spécifique.
 * * @param line_num Ligne (0 = première ligne).
 * @param col Colonne (0 = première colonne).
 */
esp_err_t st7036_set_cursor(st7036_handle_t handle, uint8_t line_num, uint8_t col);

/**
 * @brief Affiche une chaîne de caractères à la position actuelle du curseur.
 */
esp_err_t st7036_print_str(st7036_handle_t handle, const char *str);

/**
 * @brief Affiche un seul caractère. Gère les retours à la ligne '\n'.
 */
esp_err_t st7036_print_char(st7036_handle_t handle, char c);


/* -------------------------------------------------------------------------
 * Gestion de l'Apparence et du Matériel
 * ------------------------------------------------------------------------- */

/**
 * @brief Allume ou éteint l'affichage (mise en veille).
 */
esp_err_t st7036_display_on(st7036_handle_t handle, bool on);

/**
 * @brief Règle le contraste électronique du LCD.
 * * @param contrast Valeur de 0 à 15.
 */
esp_err_t st7036_set_contrast(st7036_handle_t handle, uint8_t contrast);

/**
 * @brief Gère la visibilité et le clignotement du curseur.
 */
esp_err_t st7036_set_cursor_mode(st7036_handle_t handle, bool visible, bool blink);

/**
 * @brief Règle la luminosité du rétroéclairage (si configuré avec un GPIO).
 * * @param brightness Valeur de 0 (éteint) à 255 (max).
 */
esp_err_t st7036_set_backlight(st7036_handle_t handle, uint8_t brightness);

/**
 * @brief Charge un caractère personnalisé (dessiné pixel par pixel) dans la mémoire CGRAM.
 * * @param char_num Emplacement mémoire (0 à 7).
 * @param rows Tableau de 8 octets représentant les pixels (5x8) du caractère.
 */
esp_err_t st7036_load_custom_char(st7036_handle_t handle, uint8_t char_num, const uint8_t *rows);

#ifdef __cplusplus
}
#endif