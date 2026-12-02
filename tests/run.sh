#!/bin/sh
# 7sKB のコンボと配列の切り替えを、QMK のホスト上の試験（gtest）で確かめる。実機は要らない。
#   nix develop -c tests/run.sh
# 試験は qmk_firmware の tests/ の下に無いと見つけてもらえないので、いったん写して、終わったら消す。
# コンボの定義（combos.inc）・層の番号（layers.h）・config.h は、キーマップのものをそのまま使う
set -eu

here=$(cd "$(dirname "$0")" && pwd)
keymap=$here/../keyboards/salicylic_acid3/7skb/keymaps/lazyhoge
qmk_home=${QMK_HOME:-$HOME/src/qmk_firmware}
dest=$qmk_home/tests/lazyhoge_7skb

rm -rf "$dest"
trap 'rm -rf "$dest"' EXIT
cp -r "$here/lazyhoge_7skb" "$dest"
cp "$keymap/layers.h" "$keymap/combos.inc" "$dest/"
cp "$keymap/config.h" "$dest/keymap_config.h"

make -C "$qmk_home" test:lazyhoge_7skb
