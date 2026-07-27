# zmk-behavior-jp

ZMK behavior module for using US-layout keymaps on a Japanese-layout OS.

This module provides `behaviors/jp.dtsi`, which globally overrides ZMK's
standard `&kp` behavior. Keymaps can keep using normal US-layout ZMK keycodes,
while the firmware sends the HID usage and Shift state expected by a Japanese
keyboard layout on the host OS.

This branch/tag is intended for ZMK v0.3.

## Usage

Add this module to your `config/west.yml`.

```yaml
manifest:
  remotes:
    - name: taichan1113
      url-base: https://github.com/taichan1113
  projects:
    - name: zmk-behavior-jp
      remote: taichan1113
      revision: v0.3
```

Then include the behavior in your keymap.

```dts
#include <behaviors/jp.dtsi>
```

After including it, use normal `&kp` key bindings.

```dts
&kp A
&kp N2
&kp AT
&mt RCTRL MINUS
```

The behavior is not just a keycode alias. It also accounts for Shift pressed by
another key, so `Shift + &kp N2` produces `@` on a Japanese-layout OS, matching
the US-layout keymap intent.

Hold-tap behaviors such as `&mt RCTRL MINUS` also use this conversion when they
invoke `&kp` internally. Ctrl, Alt, and GUI modifiers are preserved.

If you need to bypass conversion and send the raw HID keycode directly, use
`&kp_raw`.

```dts
&kp_raw N2
```

## Scope

This module is intentionally small:

- It targets Japanese-layout host OS settings.
- It does not provide runtime layout switching.
- It does not store settings.
- It is designed for keymaps written with US-layout ZMK keycodes.

## License

MIT License. See [LICENSE](LICENSE).
