#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "pcw.h"

/* Machine settings kept in NVS (namespace "pcw") */
typedef struct {
    uint8_t model;          /* pcw_model_t */
    bool wide_a;            /* 80-track A: on an 8256/8512 (Gotek-modified) */
} settings_t;

extern settings_t settings;

void settings_load(void);
void settings_save(void);

/* The model's RAM in KB: 256 (8256, 9256) or 512 (8512, 9512) */
uint16_t settings_ram_kb(void);
