/*
 * Alt-Tab behavior for ZMK
 *
 * Holds a modifier on first press, taps a key on each press, and
 * releases the modifier when the containing layer deactivates.
 *
 * Usage:
 *   &alt_tab LCTRL TAB    — Ctrl+Tab window switcher
 *   &alt_tab LALT TAB     — Alt+Tab window switcher
 *   &alt_tab LGUI GRAVE   — Cmd+` app switcher (macOS)
 *
 * Designed to sit on a momentary layer. While the layer key is held:
 *   - First tap: press modifier, tap key (switcher opens)
 *   - Subsequent taps: tap key (cycle through windows)
 *   - Layer deactivates (release layer key): release modifier (select)
 *
 * binding-cells: <modifier> <keycode>
 */

#define DT_DRV_COMPAT zmk_behavior_alt_tab

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/keymap.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

struct alt_tab_config {
    uint16_t hold_ms;
};

struct alt_tab_data {
    bool active;
    uint32_t modifier;
    uint32_t keycode;
    int8_t layer;
    int64_t timestamp;
};

static const struct device *active_dev;

static int on_alt_tab_pressed(struct zmk_behavior_binding *binding,
                              struct zmk_behavior_binding_event event)
{
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct alt_tab_config *cfg = dev->config;
    struct alt_tab_data *data = dev->data;

    data->modifier = binding->param1;
    data->keycode = binding->param2;
    data->timestamp = event.timestamp;

    if (!data->active) {
        data->active = true;
        data->layer = event.layer;
        active_dev = dev;

        raise_zmk_keycode_state_changed_from_encoded(data->modifier,
                                                     true, data->timestamp);
        LOG_DBG("alt_tab: modifier 0x%02x pressed", data->modifier);

        if (cfg->hold_ms > 0) {
            k_msleep(cfg->hold_ms);
        }
    }

    /* Press the key */
    raise_zmk_keycode_state_changed_from_encoded(data->keycode,
                                                 true, data->timestamp);
    LOG_DBG("alt_tab: key 0x%02x pressed", data->keycode);

    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_alt_tab_released(struct zmk_behavior_binding *binding,
                               struct zmk_behavior_binding_event event)
{
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    struct alt_tab_data *data = dev->data;

    /* Release the key, modifier stays held until layer drops */
    raise_zmk_keycode_state_changed_from_encoded(data->keycode,
                                                 false, event.timestamp);
    return ZMK_BEHAVIOR_OPAQUE;
}

static void deactivate(struct alt_tab_data *data)
{
    if (!data->active) return;

    raise_zmk_keycode_state_changed_from_encoded(data->modifier,
                                                 false, data->timestamp);
    LOG_DBG("alt_tab: modifier 0x%02x released", data->modifier);

    data->active = false;
    data->layer = -1;
    active_dev = NULL;
}

static int on_layer_state_changed(const zmk_event_t *eh)
{
    if (!active_dev) return ZMK_EV_EVENT_BUBBLE;

    struct alt_tab_data *data = active_dev->data;
    if (!data->active) return ZMK_EV_EVENT_BUBBLE;

    const struct zmk_layer_state_changed *ev = as_zmk_layer_state_changed(eh);
    if (!ev) return ZMK_EV_EVENT_BUBBLE;

    if (ev->layer == data->layer && !ev->state) {
        deactivate(data);
    }

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(behavior_alt_tab, on_layer_state_changed);
ZMK_SUBSCRIPTION(behavior_alt_tab, zmk_layer_state_changed);

static int alt_tab_init(const struct device *dev)
{
    struct alt_tab_data *data = dev->data;
    data->active = false;
    data->layer = -1;
    return 0;
}

static const struct behavior_driver_api alt_tab_api = {
    .binding_pressed = on_alt_tab_pressed,
    .binding_released = on_alt_tab_released,
};

#define ALT_TAB_INST(n)                                                \
    static struct alt_tab_data alt_tab_data_##n = {};                  \
    static const struct alt_tab_config alt_tab_config_##n = {          \
        .hold_ms = DT_INST_PROP_OR(n, hold_ms, 0),                    \
    };                                                                 \
    BEHAVIOR_DT_INST_DEFINE(n, alt_tab_init, NULL,                     \
                            &alt_tab_data_##n, &alt_tab_config_##n,    \
                            POST_KERNEL,                               \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,       \
                            &alt_tab_api);

DT_INST_FOREACH_STATUS_OKAY(ALT_TAB_INST)
