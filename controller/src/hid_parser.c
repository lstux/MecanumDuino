#include <string.h>
#include "hid_parser.h"

#define PAGE_GENERIC_DESKTOP 0x01
#define PAGE_BUTTON          0x09
#define USAGE_HAT            0x39
#define MAX_USAGES           24

typedef struct {
    uint16_t usage_page;
    int32_t  lmin, lmax;
    uint32_t lmax_u;              // Logical Max lu en non signé
    uint32_t report_size, report_count;
    uint8_t  report_id;
} hid_globals_t;

static int32_t sign_extend(uint32_t v, int size)
{
    if (size == 1) return (int8_t)v;
    if (size == 2) return (int16_t)v;
    return (int32_t)v;
}

static void add_field(hid_layout_t *out, uint8_t rid, hid_field_kind_t kind, uint8_t index,
                      uint32_t size, uint16_t offset, int32_t lmin, int32_t lmax)
{
    if (out->n_fields >= HID_MAX_FIELDS || size == 0 || size > 32) return;
    hid_field_t *f = &out->fields[out->n_fields++];
    f->report_id = rid;
    f->kind = kind;
    f->index = index;
    f->bit_size = size;
    f->bit_offset = offset;
    f->lmin = lmin;
    f->lmax = lmax;
}

bool hid_parse_descriptor(const uint8_t *d, size_t len, hid_layout_t *out)
{
    memset(out, 0, sizeof(*out));

    hid_globals_t g = {0}, stack[4];
    int sp = 0;
    uint16_t offsets[256] = {0};      // position en bits, par Report ID

    // État local (remis à zéro après chaque élément Main)
    uint32_t usages[MAX_USAGES];
    int n_usages = 0;
    uint32_t umin = 0, umax = 0;
    bool has_range = false;

    size_t i = 0;
    while (i < len) {
        uint8_t prefix = d[i];
        if (prefix == 0xFE) {         // élément long : jamais utilisé en pratique
            if (i + 1 >= len) break;
            i += 3 + d[i + 1];
            continue;
        }
        int size = prefix & 0x03;
        if (size == 3) size = 4;
        uint8_t type = (prefix >> 2) & 0x03;
        uint8_t tag = prefix >> 4;
        if (i + 1 + size > len) break;

        uint32_t uval = 0;
        for (int b = 0; b < size; b++) uval |= (uint32_t)d[i + 1 + b] << (8 * b);
        int32_t sval = sign_extend(uval, size);
        i += 1 + size;

        if (type == 1) {              // ---- Global ----
            switch (tag) {
            case 0x0: g.usage_page = uval; break;
            case 0x1: g.lmin = sval; break;
            case 0x2: g.lmax = sval; g.lmax_u = uval; break;
            case 0x7: g.report_size = uval; break;
            case 0x8: g.report_id = uval; out->uses_report_id = true; break;
            case 0x9: g.report_count = uval; break;
            case 0xA: if (sp < 4) stack[sp++] = g; break;   // Push
            case 0xB: if (sp > 0) g = stack[--sp]; break;   // Pop
            default: break;
            }
        } else if (type == 2) {       // ---- Local ----
            // Usage sur 4 octets : la page est dans les 16 bits de poids fort
            uint32_t u = (size == 4) ? uval : (((uint32_t)g.usage_page << 16) | uval);
            switch (tag) {
            case 0x0: if (n_usages < MAX_USAGES) usages[n_usages++] = u; break;
            case 0x1: umin = u; has_range = true; break;
            case 0x2: umax = u; has_range = true; break;
            default: break;
            }
        } else if (type == 0) {       // ---- Main ----
            if (tag == 0x8) {         // Input
                uint16_t *off = &offsets[g.report_id];
                bool constant = uval & 0x01;
                bool variable = uval & 0x02;
                // Logical Max codé « non signé » (ex. 0..255 sur 1 octet)
                int32_t lmin = g.lmin, lmax = g.lmax;
                if (lmax < lmin) lmax = (int32_t)g.lmax_u;

                if (!constant && variable) {
                    for (uint32_t k = 0; k < g.report_count; k++) {
                        uint32_t u;
                        if (has_range) u = umin + k;
                        else if (n_usages > 0) u = usages[k < (uint32_t)n_usages ? k : (uint32_t)n_usages - 1];
                        else u = 0;
                        if (has_range && umax && u > umax) u = umax;

                        uint16_t page = u >> 16, id = u & 0xFFFF;
                        uint16_t pos = *off + k * g.report_size;

                        if (page == PAGE_BUTTON && id >= 1 && id <= JOY_MAX_BUTTONS) {
                            add_field(out, g.report_id, HID_FIELD_BUTTON, id - 1, g.report_size, pos, lmin, lmax);
                            if (id > out->n_buttons) out->n_buttons = id;
                        } else if (page == PAGE_GENERIC_DESKTOP && id == USAGE_HAT && !out->has_hat) {
                            add_field(out, g.report_id, HID_FIELD_HAT, 0, g.report_size, pos, lmin, lmax);
                            out->has_hat = true;
                        } else if (page == PAGE_GENERIC_DESKTOP && id >= 0x30 && id <= 0x38
                                   && g.report_size > 1 && out->n_axes < JOY_MAX_AXES) {
                            add_field(out, g.report_id, HID_FIELD_AXIS, out->n_axes, g.report_size, pos, lmin, lmax);
                            out->axis_usage[out->n_axes++] = id;
                        }
                    }
                }
                *off += g.report_size * g.report_count;
            } else if (tag == 0x9 || tag == 0xB) {
                // Output / Feature : on ne fait rien, ils n'occupent pas les rapports d'entrée
            }
            // Collection (0xA) / End Collection (0xC) : rien à faire
            n_usages = 0;
            has_range = false;
            umin = umax = 0;
        }
    }
    return out->n_axes > 0 || out->n_buttons > 0;
}

static uint32_t get_bits(const uint8_t *data, size_t len, uint16_t offset, uint8_t size)
{
    uint32_t v = 0;
    for (uint8_t b = 0; b < size; b++) {
        uint16_t bit = offset + b;
        if ((size_t)(bit >> 3) >= len) break;
        if (data[bit >> 3] & (1u << (bit & 7))) v |= 1u << b;
    }
    return v;
}

void hid_decode_report(const hid_layout_t *lay, const uint8_t *rep, size_t len, joy_state_t *st)
{
    uint8_t rid = 0;
    if (lay->uses_report_id) {
        if (len < 1) return;
        rid = rep[0];
        rep++;
        len--;
    }

    for (int i = 0; i < lay->n_fields; i++) {
        const hid_field_t *f = &lay->fields[i];
        if (f->report_id != rid) continue;

        uint32_t raw = get_bits(rep, len, f->bit_offset, f->bit_size);
        int32_t v = raw;
        if (f->lmin < 0 && f->bit_size < 32 && (raw & (1u << (f->bit_size - 1))))
            v = (int32_t)(raw | ~((1u << f->bit_size) - 1));   // extension de signe

        switch (f->kind) {
        case HID_FIELD_AXIS: {
            int32_t span = f->lmax - f->lmin;
            if (span <= 0) break;
            if (v < f->lmin) v = f->lmin;
            if (v > f->lmax) v = f->lmax;
            int64_t n = (int64_t)(v - f->lmin) * (JOY_AXIS_MAX - JOY_AXIS_MIN) / span + JOY_AXIS_MIN;
            st->axis[f->index] = (int16_t)n;
            break;
        }
        case HID_FIELD_BUTTON:
            if (v) st->buttons |= 1u << f->index;
            else   st->buttons &= ~(1u << f->index);
            break;
        case HID_FIELD_HAT: {
            int32_t steps = f->lmax - f->lmin + 1;        // 8 (ou 4 pour un chapeau 4 directions)
            if (v < f->lmin || v > f->lmax || steps <= 0) st->hat = JOY_HAT_CENTER;
            else st->hat = (uint8_t)((v - f->lmin) * 8 / steps);
            break;
        }
        }
    }
}
