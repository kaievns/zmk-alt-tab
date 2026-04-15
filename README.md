# ZMK Alt-Tab

ZMK behavior for Alt-Tab style window switching. Holds a modifier on first
press, taps a key on each press, and releases the modifier when the containing
layer deactivates.

Designed to sit on a momentary layer so the modifier lifecycle is tied to
the layer key — hold thumb to enter the layer, tap to cycle, release thumb
to select.

## Usage

Add this repo as a git submodule and reference it in your build:

```makefile
EXTRA_MODULES := /path/to/zmk-alt-tab
```

### Devicetree

```dts
/ {
    behaviors {
        alt_tab: alt_tab {
            compatible = "zmk,behavior-alt-tab";
            #binding-cells = <2>;
            /* hold-ms = <10>; */  /* optional delay before first tab */
        };
    };
};
```

### Keymap

Place `&alt_tab` on a momentary layer. The first parameter is the modifier,
the second is the key to tap:

```dts
/* On a layer activated by &mo or &lt */
&alt_tab LCTRL TAB     /* Ctrl+Tab window switcher */
&alt_tab LALT TAB      /* Alt+Tab window switcher */
&alt_tab LGUI GRAVE    /* Cmd+` app switcher (macOS) */
```

### How it works

1. **First tap**: presses the modifier, taps the key (switcher opens)
2. **Subsequent taps**: taps the key (cycles through windows)
3. **Layer deactivates** (release the layer key): releases the modifier (window selected)

No extra layers, macros, or cleanup logic needed.

## Copyright & License

Everything is released under the terms of the MIT license
