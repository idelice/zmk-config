/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 *
 * Receives the active layer from the split central and announces it to the
 * display. Registered without a devicetree node: the central addresses it by
 * name through the split transport.
 */

#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/iterable_sections.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/lsync.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

ZMK_EVENT_IMPL(zmk_lsync_state_changed);

static int on_pressed(struct zmk_behavior_binding *binding,
                      struct zmk_behavior_binding_event event) {
    raise_zmk_lsync_state_changed((struct zmk_lsync_state_changed){.layer = binding->param1});
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_released(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api lsync_driver_api = {
    .locality = BEHAVIOR_LOCALITY_EVENT_SOURCE,
    .binding_pressed = on_pressed,
    .binding_released = on_released,
};

DEVICE_DEFINE(lsync_behavior, ZMK_LSYNC_BEHAVIOR_NAME, NULL, NULL, NULL, NULL, POST_KERNEL,
              CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &lsync_driver_api);

static const STRUCT_SECTION_ITERABLE(zmk_behavior_ref, lsync_behavior_ref) = {
    .device = DEVICE_GET(lsync_behavior),
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .metadata = {.display_name = "Layer sync"},
#endif
};
