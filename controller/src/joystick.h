// État du joystick USB, décodé à partir de son descripteur de rapport HID.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define JOY_MAX_AXES     8
#define JOY_MAX_BUTTONS  32
#define JOY_HAT_CENTER   8      // valeur du chapeau chinois au repos

#define JOY_AXIS_MIN     (-1000)
#define JOY_AXIS_MAX     1000

typedef struct {
    bool     connected;
    uint16_t vid, pid;
    char     name[32];

    uint8_t  n_axes;
    uint8_t  axis_usage[JOY_MAX_AXES];  // 0x30 = X, 0x31 = Y, 0x32 = Z, 0x35 = Rz, 0x36 = Slider...
    int16_t  axis[JOY_MAX_AXES];        // normalisé -1000..+1000

    uint8_t  n_buttons;
    uint32_t buttons;                   // bit n = bouton n+1

    bool     has_hat;
    uint8_t  hat;                       // 0 = haut, puis sens horaire par 45°, 8 = centre

    uint32_t reports;                   // nombre de rapports reçus
} joy_state_t;

// Démarre la pile USB hôte et le pilote HID (tâches sur le cœur 0).
void joy_usb_start(void);

// Copie l'état courant (thread-safe).
void joy_get(joy_state_t *out);

// Nom court d'un axe à partir de son « usage » HID (« X », « Y », « Rz »...).
const char *joy_axis_name(uint8_t usage);
