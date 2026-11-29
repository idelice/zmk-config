/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#include <zmk/event_manager.h>

/* Keep this under 16 bytes: it travels in the split wire payload. */
#define ZMK_LSYNC_BEHAVIOR_NAME "lsync"

struct zmk_lsync_state_changed {
    uint8_t layer;
};

ZMK_EVENT_DECLARE(zmk_lsync_state_changed);
