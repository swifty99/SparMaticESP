/* Gemeinsames Abbild. Jedes Feld hat genau einen Schreiber (Kommentar); andere lesen nur. */
#pragma once
#include <stdint.h>
#include <stdbool.h>

enum mode { MODE_AUTONOM, MODE_SOLLWERT, MODE_VENTIL };
enum err {
	ERR_ADAPT   = 1 << 0,
	ERR_BLOCKED = 1 << 1,
	ERR_NTC     = 1 << 2,
	ERR_BATT    = 1 << 3,
	ERR_LINK    = 1 << 4,
};

typedef struct {
	int16_t  t_ntc;        /* 1/100 °C, ctl */
	int16_t  t_ext;        /* 1/100 °C, link (über ctl_set_ext) */
	int16_t  t_room;       /* Regelgröße, ctl */
	int16_t  target;       /* 1/100 °C, ctl (Setter ctl_set_target) */
	uint8_t  mode;         /* enum mode, ctl */
	uint16_t pos;          /* Flanken ab zu, motor */
	uint16_t travel;       /* Hub in Flanken, motor */
	bool     adapted;      /* motor */
	uint16_t vbat_mv;      /* clock/power */
	uint8_t  errors;       /* enum err, je Bit der zuständige Melder */
	bool     window;       /* ctl */
	bool     link_ok;      /* link */
	bool     fallback;     /* link/fallback */
	bool     locked;       /* ui */
	bool     commissioning;/* commission */
	uint32_t uptime_s;     /* clock */
} state_t;

extern state_t g_st;
