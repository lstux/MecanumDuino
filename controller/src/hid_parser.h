// Analyseur minimal de descripteur de rapport HID, pour joysticks et manettes.
// Il retient les axes (page Generic Desktop 0x30..0x38), le chapeau chinois (0x39)
// et les boutons (page 0x09) des rapports d'entrée.
#pragma once
#include "joystick.h"

#define HID_MAX_FIELDS 48

typedef enum { HID_FIELD_AXIS, HID_FIELD_BUTTON, HID_FIELD_HAT } hid_field_kind_t;

typedef struct {
    uint8_t  report_id;
    uint8_t  kind;        // hid_field_kind_t
    uint8_t  index;       // numéro d'axe ou de bouton
    uint8_t  bit_size;
    uint16_t bit_offset;  // après l'octet de Report ID éventuel
    int32_t  lmin, lmax;  // Logical Minimum / Maximum
} hid_field_t;

typedef struct {
    hid_field_t fields[HID_MAX_FIELDS];
    uint8_t  n_fields;
    bool     uses_report_id;
    uint8_t  n_axes;
    uint8_t  axis_usage[JOY_MAX_AXES];
    uint8_t  n_buttons;
    bool     has_hat;
} hid_layout_t;

// Analyse le descripteur. Renvoie false s'il n'y a ni axe ni bouton.
bool hid_parse_descriptor(const uint8_t *desc, size_t len, hid_layout_t *out);

// Décode un rapport d'entrée et met à jour axes / boutons / chapeau de st.
void hid_decode_report(const hid_layout_t *lay, const uint8_t *rep, size_t len, joy_state_t *st);
