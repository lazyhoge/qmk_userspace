# lazyhoge の QMK キーマップ

自作の **7sKB**（Salicylic Acid、`salicylic_acid3/7skb/rev1`、Pro Micro の分割）のキーマップ。
普段使いの Cornix（ZMK、[lazyhoge/zmk-keyboard-cornix](https://github.com/lazyhoge/zmk-keyboard-cornix) の
`config/cornix.keymap`）と同じ指の動きで打てるように寄せてある。対応の決め方は
`keyboards/salicylic_acid3/7skb/keymaps/lazyhoge/keymap.c` の先頭に書いた。

キーマップの正本はこのリポジトリだけにする（VIA は入れていない）。

## 配列の切り替え（大西配列）

Cornix と同じく、num＋記号（左の親指の2つ）を押したまま **U で大西配列、Y で QWERTY**。電源を入れ直すと QWERTY に戻る。
大西のあいだは、英数・かなのコンボが1段下（X+V・D+J の位置）に移り、ESC と修飾キーのコンボは直前の打鍵から
150ms 空いたときだけ効く（Cornix の `require-prior-idle-ms`）。

## 試験

コンボと配列の切り替えは、実機なしで確かめられる（QMK のホスト上の試験。push のたびに Actions でも走る）。

```sh
nix develop -c tests/run.sh
```

試験は `tests/lazyhoge_7skb/`。コンボの定義（`combos.inc`）・層の番号（`layers.h`）・`config.h` はキーマップのものを
そのまま使う。キーの表（`keymap.c` の `LAYOUT`）は試験の対象外で、試験に要る位置だけを試験の側に書き写している。

## ビルド

```sh
nix develop -c qmk compile -kb salicylic_acid3/7skb/rev1 -km lazyhoge
```

`qmk_firmware` は `$QMK_HOME`（既定 `~/src/qmk_firmware`）に置く。

## 書き込み

左右の Pro Micro に同じファームを書く（左右の判定は基板のピンでするので、ファームは1つ）。

```sh
nix develop -c qmk flash -kb salicylic_acid3/7skb/rev1 -km lazyhoge
```

待ち受けが出たら、書く側をブートローダーに入れる（8秒の窓がある）。

- 今のファームがこのキーマップなら: Navi（右の親指の外側）を押したまま右下の RGUI で APPS に入り、左上の Esc（`QK_BOOT`）
- それ以外: その側のリセットスイッチを押す

hm-wks-01 では、ブートローダーのシリアルは `lh.hardware.qmkKeyboards`（qmk-udev-rules）で本人のセッションから開ける。

---

# QMK Userspace

This is a template repository which allows for an external set of QMK keymaps to be defined and compiled. This is useful for users who want to maintain their own keymaps without having to fork the [main QMK repository](https://github.com/qmk/qmk_firmware). You must still fork the main QMK repository if writing firmware for a *new* keyboard.

## Howto configure your build targets

1. Run the normal `qmk setup` procedure if you haven't already done so -- see [QMK Docs](https://docs.qmk.fm/#/newbs) for details.
1. Fork this repository
1. Clone your fork to your local machine
1. Enable userspace in QMK config using `qmk config user.overlay_dir="$(realpath qmk_userspace)"`
1. Add a new keymap for your board using `qmk new-keymap`
    * This will create a new keymap in the `keyboards` directory, in the same location that would normally be used in the main QMK repository. For example, if you wanted to add a keymap for the Planck, it will be created in `keyboards/planck/keymaps/<your keymap name>`
    * You can also create a new keymap using `qmk new-keymap -kb <your_keyboard> -km <your_keymap>`
    * Alternatively, add your keymap manually by placing it in the location specified above.
    * `layouts/<layout name>/<your keymap name>/keymap.*` is also supported if you prefer the layout system
1. Add your keymap(s) to the build by running `qmk userspace-add -kb <your_keyboard> -km <your_keymap>`
    * This will automatically update your `qmk.json` file
    * Corresponding `qmk userspace-remove -kb <your_keyboard> -km <your_keymap>` will delete it
    * Listing the build targets can be done with `qmk userspace-list`
1. Commit your changes

## Howto build with GitHub

1. In the GitHub Actions tab, enable workflows
1. Push your changes above to your forked GitHub repository
1. Look at the GitHub Actions for a new actions run
1. Wait for the actions run to complete
1. Inspect the Releases tab on your repository for the latest firmware build

## Howto build locally

1. Run the normal `qmk setup` procedure if you haven't already done so -- see [QMK Docs](https://docs.qmk.fm/#/newbs) for details.
1. Fork this repository
1. Clone your fork to your local machine
1. `cd` into this repository's clone directory
1. Set global userspace path: `qmk config user.overlay_dir="$(realpath .)"` -- you MUST be located in the cloned userspace location for this to work correctly
    * This will be automatically detected if you've `cd`ed into your userspace repository, but the above makes your userspace available regardless of your shell location.
1. Compile normally: `qmk compile -kb your_keyboard -km your_keymap` or `make your_keyboard:your_keymap`

Alternatively, if you configured your build targets above, you can use `qmk userspace-compile` to build all of your userspace targets at once.

## Extra info

If you wish to point GitHub actions to a different repository, a different branch, or even a different keymap name, you can modify `.github/workflows/build_binaries.yml` to suit your needs.

To override the `build` job, you can change the following parameters to use a different QMK repository or branch:
```
    with:
      qmk_repo: qmk/qmk_firmware
      qmk_ref: master
```

If you wish to manually manage `qmk_firmware` using git within the userspace repository, you can add `qmk_firmware` as a submodule in the userspace directory instead. GitHub Actions will automatically use the submodule at the pinned revision if it exists, otherwise it will use the default latest revision of `qmk_firmware` from the main repository.

This can also be used to control which fork is used, though only upstream `qmk_firmware` will have support for external userspace until other manufacturers update their forks.

1. (First time only) `git submodule add https://github.com/qmk/qmk_firmware.git`
1. (To update) `git submodule update --init --recursive`
1. Commit your changes to your userspace repository
