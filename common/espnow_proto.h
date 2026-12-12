// Protocole ESP-NOW télécommande <-> MecanumDuino.
// Partagé par les deux projets : controller/ (ESP-IDF) et le robot (Arduino, build_flags -Icommon).
//
// En-tête autonome (C pur, utilisable tel quel en C++ Arduino côté robot) : seul
// <stdint.h> est nécessaire.
//
// Fonctionnement :
//  - Wi-Fi en mode STA sans connexion, sur un canal fixe ESPNOW_CHANNEL (1 par défaut),
//    identique des deux côtés.
//  - La télécommande envoie un paquet RC toutes les 10 ms (100 Hz). Tant que le robot
//    n'a pas répondu, elle l'envoie en broadcast (FF:FF:FF:FF:FF:FF). Dès la première
//    télémétrie valide reçue, elle retient l'adresse MAC de l'expéditeur et passe en unicast.
//  - Le robot n'accepte que les trames valides (magic, version, CRC) dont bind_id
//    correspond au sien ; il répond par un paquet de télémétrie (par ex. toutes les 100 ms)
//    à l'adresse de la télécommande.
//  - Failsafe côté robot : plus de trame RC valide pendant ESPNOW_FAILSAFE_MS (200 ms)
//    -> moteurs arrêtés, robot désarmé.
//
// Tous les champs sont en petit-boutiste (natif sur ESP32). Le dernier octet de chaque
// paquet est un CRC8 DVB-S2 (polynôme 0xD5, le même que CRSF) calculé sur tout ce qui précède.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define ESPNOW_MAGIC          0x4D44     // 'D' 'M' en mémoire, « MD »
#define ESPNOW_VERSION        1
#define ESPNOW_CHANNEL_DEFAULT 1
#define ESPNOW_FAILSAFE_MS    200
#define ESPNOW_NUM_CHANNELS   16

// Format CRSF des voies
#define CRSF_CH_MIN           172
#define CRSF_CH_MID           992
#define CRSF_CH_MAX           1811

enum {
    ESPNOW_TYPE_RC  = 1,     // télécommande -> robot
    ESPNOW_TYPE_TLM = 2,     // robot -> télécommande
};

// Drapeaux du paquet RC
#define ESPNOW_RC_ARMED       0x01   // armement demandé
#define ESPNOW_RC_FAILSAFE    0x02   // aucune entrée valide côté télécommande

// Drapeaux du paquet de télémétrie
#define ESPNOW_TLM_ARMED      0x01   // robot armé

typedef struct __attribute__((packed)) {
    uint16_t magic;          // ESPNOW_MAGIC
    uint8_t  version;        // ESPNOW_VERSION
    uint8_t  type;           // ESPNOW_TYPE_*
    uint32_t bind_id;        // identifiant d'appairage
    uint16_t seq;            // numéro de séquence (s'incrémente à chaque envoi)
} espnow_hdr_t;              // 10 octets

typedef struct __attribute__((packed)) {
    espnow_hdr_t hdr;
    uint16_t ch[ESPNOW_NUM_CHANNELS];   // 172..1811, centre 992
    uint8_t  flags;                     // ESPNOW_RC_*
    uint8_t  crc;
} espnow_rc_t;               // 44 octets

typedef struct __attribute__((packed)) {
    espnow_hdr_t hdr;
    uint16_t vbat_mv;        // tension batterie en mV
    uint8_t  vbat_pct;       // charge estimée 0..100
    int8_t   rssi;           // réservé : rempli par la télécommande à la réception
    uint8_t  flags;          // ESPNOW_TLM_*
    uint8_t  lq;             // % de trames RC reçues sur la dernière seconde
    uint8_t  crc;
} espnow_tlm_t;              // 17 octets

#ifdef __cplusplus
static_assert(sizeof(espnow_rc_t) == 44, "taille espnow_rc_t");
static_assert(sizeof(espnow_tlm_t) == 17, "taille espnow_tlm_t");
#else
_Static_assert(sizeof(espnow_rc_t) == 44, "taille espnow_rc_t");
_Static_assert(sizeof(espnow_tlm_t) == 17, "taille espnow_tlm_t");
#endif

// CRC8 DVB-S2 (polynôme 0xD5), comme CRSF
static inline uint8_t espnow_crc8(const uint8_t *data, size_t len)
{
    uint8_t crc = 0;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0xD5) : (uint8_t)(crc << 1);
    }
    return crc;
}

// Identifiant d'appairage : hash FNV-1a 32 bits d'une phrase commune aux deux côtés
static inline uint32_t espnow_bind_id(const char *phrase)
{
    uint32_t h = 2166136261u;
    for (; *phrase; phrase++) {
        h ^= (uint8_t)*phrase;
        h *= 16777619u;
    }
    return h;
}

static inline void espnow_fill_hdr(espnow_hdr_t *h, uint8_t type, uint32_t bind_id, uint16_t seq)
{
    h->magic = ESPNOW_MAGIC;
    h->version = ESPNOW_VERSION;
    h->type = type;
    h->bind_id = bind_id;
    h->seq = seq;
}

static inline void espnow_build_rc(espnow_rc_t *p, uint32_t bind_id, uint16_t seq,
                                   const uint16_t ch[ESPNOW_NUM_CHANNELS], uint8_t flags)
{
    espnow_fill_hdr(&p->hdr, ESPNOW_TYPE_RC, bind_id, seq);
    memcpy(p->ch, ch, sizeof(p->ch));
    p->flags = flags;
    p->crc = espnow_crc8((const uint8_t *)p, sizeof(*p) - 1);
}

static inline void espnow_build_tlm(espnow_tlm_t *p, uint32_t bind_id, uint16_t seq,
                                    uint16_t vbat_mv, uint8_t vbat_pct, uint8_t flags, uint8_t lq)
{
    espnow_fill_hdr(&p->hdr, ESPNOW_TYPE_TLM, bind_id, seq);
    p->vbat_mv = vbat_mv;
    p->vbat_pct = vbat_pct;
    p->rssi = 0;
    p->flags = flags;
    p->lq = lq;
    p->crc = espnow_crc8((const uint8_t *)p, sizeof(*p) - 1);
}

// Vérifie un paquet reçu : taille attendue pour son type, magic, version, bind_id et CRC.
// Renvoie le type (ESPNOW_TYPE_*) ou 0 si le paquet est invalide.
static inline uint8_t espnow_check(const uint8_t *data, size_t len, uint32_t bind_id)
{
    if (len < sizeof(espnow_hdr_t) + 1) return 0;
    espnow_hdr_t h;
    memcpy(&h, data, sizeof(h));
    if (h.magic != ESPNOW_MAGIC || h.version != ESPNOW_VERSION || h.bind_id != bind_id) return 0;
    size_t expected = (h.type == ESPNOW_TYPE_RC) ? sizeof(espnow_rc_t)
                    : (h.type == ESPNOW_TYPE_TLM) ? sizeof(espnow_tlm_t) : 0;
    if (expected == 0 || len != expected) return 0;
    if (espnow_crc8(data, len - 1) != data[len - 1]) return 0;
    return h.type;
}
