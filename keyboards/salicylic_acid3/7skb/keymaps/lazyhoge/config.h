#pragma once

// コンボは Cornix（ZMK の key-positions）と同じく、物理の位置で決める。
// 位置は keymap.c の COMBO_REF の層（切り替えて使うことのない、位置を引くためだけの層）に書く
#define COMBO_ONLY_FROM_LAYER 8
// 層と、直前の打鍵からの間で、コンボを効かせるかを決める（combos.inc の combo_should_trigger）。
// これが無いと combo_should_trigger は呼ばれない
#define COMBO_SHOULD_TRIGGER
