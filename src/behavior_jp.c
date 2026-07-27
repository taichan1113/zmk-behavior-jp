/*
 * SPDX-License-Identifier: MIT
 *
 * Interpret ZMK keycodes with US layout semantics, then emit the keycode
 * needed to produce the same character on a Japanese-layout host.
 */

#define DT_DRV_COMPAT zmk_behavior_jp

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include <drivers/behavior.h>
#include <dt-bindings/zmk/keys.h>
#include <dt-bindings/zmk/modifiers.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/hid.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#define SHIFT_MODS (MOD_LSFT | MOD_RSFT)
#define MAX_ACTIVE_JP_KEYS 16

struct jp_keycode_map {
    uint32_t us;
    uint32_t jp;
};

/* Entries not listed here have the same HID combination on US and JIS layouts. */
static const struct jp_keycode_map keycode_map[] = {
    {EQUAL, LS(MINUS)},
    {CARET, EQUAL},
    {TILDE, LS(EQUAL)},
    {AT_SIGN, LEFT_BRACKET},
    {GRAVE, LS(LEFT_BRACKET)},
    {LEFT_BRACKET, RIGHT_BRACKET},
    {RIGHT_BRACKET, NUHS},
    {LEFT_BRACE, LS(RIGHT_BRACKET)},
    {RIGHT_BRACE, LS(NUHS)},
    {PLUS, LS(SEMICOLON)},
    {COLON, SINGLE_QUOTE},
    {ASTERISK, LS(SINGLE_QUOTE)},
    {DOUBLE_QUOTES, LS(N2)},
    {AMPERSAND, LS(N6)},
    {SINGLE_QUOTE, LS(N7)},
    {LEFT_PARENTHESIS, LS(N8)},
    {RIGHT_PARENTHESIS, LS(N9)},
    {UNDERSCORE, LS(INT1)},
    {BACKSLASH, INT1},
    {PIPE, LS(INT3)},
};

struct active_jp_key {
    bool used;
    uint32_t position;
    uint32_t encoded;
    zmk_mod_flags_t masked_mods;
};

static struct active_jp_key active_keys[MAX_ACTIVE_JP_KEYS];

static uint32_t lookup_jp_keycode(uint32_t encoded, zmk_mod_flags_t explicit_mods,
                                  zmk_mod_flags_t *masked_mods) {
    const zmk_mod_flags_t binding_mods = SELECT_MODS(encoded);
    const zmk_mod_flags_t active_shift = (binding_mods | explicit_mods) & SHIFT_MODS;
    const uint32_t base_keycode = STRIP_MODS(encoded);
    const uint32_t semantic_keycode =
        active_shift ? APPLY_MODS(MOD_LSFT, base_keycode) : base_keycode;

    *masked_mods = 0;

    for (size_t i = 0; i < ARRAY_SIZE(keycode_map); i++) {
        if (keycode_map[i].us != semantic_keycode) {
            continue;
        }

        const zmk_mod_flags_t output_mods = SELECT_MODS(keycode_map[i].jp);
        if (active_shift && !(output_mods & SHIFT_MODS)) {
            *masked_mods = explicit_mods & SHIFT_MODS;
        }

        const zmk_mod_flags_t preserved_mods = binding_mods & ~SHIFT_MODS;
        return APPLY_MODS(preserved_mods | output_mods, STRIP_MODS(keycode_map[i].jp));
    }

    return encoded;
}

static void update_masked_modifiers(void) {
    zmk_mod_flags_t masked_mods = 0;

    for (size_t i = 0; i < ARRAY_SIZE(active_keys); i++) {
        if (active_keys[i].used) {
            masked_mods |= active_keys[i].masked_mods;
        }
    }

    if (masked_mods) {
        zmk_hid_masked_modifiers_set(masked_mods);
    } else {
        zmk_hid_masked_modifiers_clear();
    }
}

static struct active_jp_key *find_active_key(uint32_t position) {
    for (size_t i = 0; i < ARRAY_SIZE(active_keys); i++) {
        if (active_keys[i].used && active_keys[i].position == position) {
            return &active_keys[i];
        }
    }

    return NULL;
}

static struct active_jp_key *allocate_active_key(uint32_t position) {
    struct active_jp_key *slot = find_active_key(position);
    if (slot) {
        return slot;
    }

    for (size_t i = 0; i < ARRAY_SIZE(active_keys); i++) {
        if (!active_keys[i].used) {
            active_keys[i].used = true;
            active_keys[i].position = position;
            return &active_keys[i];
        }
    }

    return NULL;
}

static int on_jp_pressed(struct zmk_behavior_binding *binding,
                         struct zmk_behavior_binding_event event) {
    struct active_jp_key *slot = allocate_active_key(event.position);
    if (!slot) {
        LOG_ERR("no free state slot for position %u", event.position);
        return -ENOMEM;
    }

    slot->encoded =
        lookup_jp_keycode(binding->param1, zmk_hid_get_explicit_mods(), &slot->masked_mods);
    update_masked_modifiers();

    LOG_DBG("position %u keycode 0x%08X -> 0x%08X", event.position, binding->param1,
            slot->encoded);
    return raise_zmk_keycode_state_changed_from_encoded(slot->encoded, true, event.timestamp);
}

static int on_jp_released(struct zmk_behavior_binding *binding,
                          struct zmk_behavior_binding_event event) {
    struct active_jp_key *slot = find_active_key(event.position);
    if (!slot) {
        LOG_WRN("missing state for position %u", event.position);
        return raise_zmk_keycode_state_changed_from_encoded(binding->param1, false,
                                                            event.timestamp);
    }

    const uint32_t encoded = slot->encoded;
    const int ret =
        raise_zmk_keycode_state_changed_from_encoded(encoded, false, event.timestamp);

    slot->used = false;
    slot->masked_mods = 0;
    update_masked_modifiers();

    return ret;
}

#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
static const struct behavior_parameter_value_metadata param_values[] = {{
    .display_name = "Key",
    .type = BEHAVIOR_PARAMETER_VALUE_TYPE_HID_USAGE,
}};

static const struct behavior_parameter_metadata_set param_metadata_set[] = {{
    .param1_values = param_values,
    .param1_values_len = ARRAY_SIZE(param_values),
}};

static const struct behavior_parameter_metadata metadata = {
    .sets_len = ARRAY_SIZE(param_metadata_set),
    .sets = param_metadata_set,
};
#endif

static const struct behavior_driver_api behavior_jp_driver_api = {
    .locality = BEHAVIOR_LOCALITY_CENTRAL,
    .binding_pressed = on_jp_pressed,
    .binding_released = on_jp_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .parameter_metadata = &metadata,
#endif
};

#define JP_INST(n)                                                                                 \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_jp_driver_api);

DT_INST_FOREACH_STATUS_OKAY(JP_INST)

#endif
