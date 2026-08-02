# zmk-behavior-jp

[English](#english) | [日本語](#japanese)

<a id="english"></a>

## English

`zmk-behavior-jp` lets a ZMK keymap written with US-layout keycodes produce
the intended characters on a host OS configured for a Japanese (JIS) keyboard
layout. It targets ZMK v0.3.

The module replaces ZMK's standard `&kp` behavior with a conversion-aware
version. For keycodes that differ between US and JIS layouts, it emits the
appropriate JIS HID keycode and Shift state. Keycodes with the same meaning on
both layouts pass through unchanged.

This is useful when the keymap should remain readable as a US-layout keymap:

```dts
&kp AT       /* Produces @ on a JIS host. */
&kp LBRACKET /* Produces [ on a JIS host. */
&kp PIPE     /* Produces | on a JIS host. */
```

### Install

Add the module to `config/west.yml`. Use `BP` as the remote name:

```yaml
manifest:
  remotes:
    - name: zmkfirmware
      url-base: https://github.com/zmkfirmware
    - name: BP
      url-base: https://github.com/taichan1113

  projects:
    - name: zmk
      remote: zmkfirmware
      revision: v0.3
      import: app/west.yml

    - name: zmk-behavior-jp
      remote: BP
      revision: v0.3

  self:
    path: config
```

Fetch it with:

```sh
west update zmk-behavior-jp
```

### Enable it in a keymap

Include the behavior after `behaviors.dtsi` and after any other included file
that redefines `&kp`.

```dts
#include <behaviors.dtsi>
#include <behaviors/jp.dtsi>
```

No keymap-wide binding rewrite is needed: existing `&kp` bindings use the
conversion automatically.

```dts
bindings = <
    &kp AT
    &kp CARET
    &kp LBRACKET
    &kp RBRACKET
    &kp PIPE
>;
```

`&mt`, `&lt`, sticky keys, and other behaviors that invoke `&kp` inherit the
conversion. Explicit Ctrl, Alt, and GUI modifiers are retained. Shift is
handled specially so an externally held Shift also produces the US-layout
meaning on a JIS host; for example, `Shift + &kp N2` produces `@`.

### Bypass conversion

`&kp_raw` is provided for bindings that must send the original HID keycode
without JIS conversion:

```dts
&kp_raw N2
&kp_raw INT3
```

### Customization and parameters

This module intentionally has no Devicetree or Kconfig tuning parameters and
does not provide runtime layout switching. It is a fixed US-to-JIS conversion
table. Use `&kp_raw` for an individual exception; modify the table in
`src/behavior_jp.c` only when changing the module's global conversion policy.

### Scope

- Requires the host OS to use a Japanese/JIS keyboard layout.
- Intended for keymaps authored with US-layout ZMK keycodes.
- Runs on the split central side, as required by its keycode-event handling.
- Does not translate mouse, consumer, Bluetooth, or other non-keyboard
  bindings.

<a id="japanese"></a>

## 日本語

`zmk-behavior-jp` は、US 配列のキーコードで書いた ZMK キーマップを、
日本語（JIS）配列に設定した OS で意図どおりの文字として入力するための
モジュールです。対象は ZMK v0.3 です。

このモジュールは標準の `&kp` を変換対応版に置き換えます。US/JIS で異なる
キーコードについては、JIS 側で同じ文字を出す HID キーコードと Shift 状態を
送ります。両配列で意味が同じキーはそのまま通過します。

US 配列として読みやすいキーマップを保ったまま利用できます。

```dts
&kp AT       /* JIS 配列ホストで @ を入力します。 */
&kp LBRACKET /* JIS 配列ホストで [ を入力します。 */
&kp PIPE     /* JIS 配列ホストで | を入力します。 */
```

### 導入

`config/west.yml` にモジュールを追加します。remote 名には `BP` を使います。

```yaml
manifest:
  remotes:
    - name: zmkfirmware
      url-base: https://github.com/zmkfirmware
    - name: BP
      url-base: https://github.com/taichan1113

  projects:
    - name: zmk
      remote: zmkfirmware
      revision: v0.3
      import: app/west.yml

    - name: zmk-behavior-jp
      remote: BP
      revision: v0.3

  self:
    path: config
```

追加後に取得します。

```sh
west update zmk-behavior-jp
```

### キーマップで有効化

`behaviors.dtsi` の後、さらに `&kp` を再定義する dtsi がある場合はそれらの後で
読み込みます。

```dts
#include <behaviors.dtsi>
#include <behaviors/jp.dtsi>
```

既存の `&kp` を書き換える必要はありません。すべて自動的に変換されます。

```dts
bindings = <
    &kp AT
    &kp CARET
    &kp LBRACKET
    &kp RBRACKET
    &kp PIPE
>;
```

`&mt`、`&lt`、sticky key など、内部で `&kp` を呼び出す behavior も変換を
引き継ぎます。明示的な Ctrl、Alt、GUI 修飾は維持されます。外部から Shift を
押している場合も US 配列としての意味になるよう処理するため、たとえば
`Shift + &kp N2` は JIS 配列ホストでも `@` を入力します。

### 変換を使わない場合

変換せず元の HID キーコードを送りたい箇所には `&kp_raw` を使います。

```dts
&kp_raw N2
&kp_raw INT3
```

### カスタマイズとパラメータ

このモジュールには、意図的に Devicetree / Kconfig の調整パラメータや
ランタイム配列切り替えはありません。US-to-JIS の固定変換表です。
個別の例外には `&kp_raw` を使い、モジュール全体の変換方針を変更する場合だけ
`src/behavior_jp.c` の変換表を編集してください。

### 対象範囲

- ホスト OS が日本語（JIS）キーボード配列に設定されている必要があります。
- US 配列の ZMK キーコードで書いたキーマップ向けです。
- keycode event を扱うため、分割キーボードでは central 側で動作します。
- マウス、consumer、Bluetooth などの非キーボード binding は変換しません。
