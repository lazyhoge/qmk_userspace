#pragma once

// 層の番号は Cornix（config/cornix.keymap）の並びに合わせる
enum layers {
    BASE = 0,  // Cornix の QWERTY（0）
    ONISHI,    // Cornix の ONISHI（1）
    NUM,       // Cornix の num（2）
    SYM,       // Cornix の Symbol_layer（3）
    NAVI,      // Cornix の Navi_layer（4）
    MOVE,      // Cornix の MOVE（5）
    ADJUST,    // Cornix の Adjust_layer（6）。配列の切り替えだけ
    APPS,      // Cornix の appswin（7）
    COMBO_REF, // コンボの位置を引くためだけの層。切り替えて使うことはない
};
