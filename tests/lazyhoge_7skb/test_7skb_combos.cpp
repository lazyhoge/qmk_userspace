// 7sKB のコンボと配列の切り替えの試験。コンボの定義は、キーマップの combos.inc をそのまま使う。
// キーの表は、試験に要る位置だけをここに書き写している（keymap.c の LAYOUT の表そのものは確かめない）

#include "keyboard_report_util.hpp"
#include "keycode.h"
#include "test_common.h"
#include "test_driver.hpp"
#include "test_fixture.hpp"
#include "test_keymap_key.hpp"

extern "C" {
#include "quantum.h"

#include "layers.h"
}

using testing::_;
using testing::InSequence;

namespace {

const unsigned IDLE = 300; // コンボの待ち（50ms）も、大西の 150ms も過ぎる長さ

// 物理の1キー。BASE と ONISHI のキーコードと、コンボに使う位置かどうか
struct Phys {
    uint8_t  col, row;
    uint16_t base;
    uint16_t onishi; // KC_TRNS なら BASE のまま
    bool     in_combo;
};

// 英字は QWERTY の名前で呼ぶ（S の位置は、大西では I）
const Phys P_W{0, 0, KC_W, KC_L, true};
const Phys P_R{1, 0, KC_R, KC_COMM, true};
const Phys P_T{2, 0, KC_T, KC_DOT, false};
const Phys P_Y{3, 0, KC_Y, KC_F, false};
const Phys P_U{4, 0, KC_U, KC_W, false};
const Phys P_S{0, 1, KC_S, KC_I, true};
const Phys P_F{1, 1, KC_F, KC_O, true};
const Phys P_J{2, 1, KC_J, KC_T, true};
const Phys P_L{3, 1, KC_L, KC_S, true};
const Phys P_X{0, 2, KC_X, KC_X, true};
const Phys P_V{1, 2, KC_V, KC_V, true};
const Phys P_M{2, 2, KC_M, KC_D, true};
const Phys P_DOT{3, 2, KC_DOT, KC_J, true};
// 親指
const Phys P_NUM{0, 3, LT(NUM, KC_ESC), KC_TRNS, true};
const Phys P_SYM{1, 3, MO(SYM), KC_TRNS, true};
const Phys P_SPC{2, 3, KC_SPC, KC_TRNS, true};
const Phys P_ENT{3, 3, KC_ENT, KC_TRNS, true};
const Phys P_BSPC{4, 3, KC_BSPC, KC_TRNS, true};
const Phys P_NAVI{5, 3, MO(NAVI), KC_TRNS, true};
// 右端の列の Enter と BS（7sKB だけのキー。コンボには使わない）
const Phys P_ENT_EDGE{6, 3, KC_ENT, KC_TRNS, false};
const Phys P_BSPC_EDGE{7, 3, KC_BSPC, KC_TRNS, false};

const Phys ALL[] = {P_W, P_R, P_T, P_Y, P_U, P_S, P_F, P_J, P_L, P_X, P_V, P_M, P_DOT, P_NUM, P_SYM, P_SPC, P_ENT, P_BSPC, P_NAVI, P_ENT_EDGE, P_BSPC_EDGE};

bool same(const Phys& a, const Phys& b) {
    return a.col == b.col && a.row == b.row;
}

} // namespace

class Kb7 : public TestFixture {
  protected:
    void SetUp() override {
        // 時刻 0 ちょうどに押したコンボのキーは、QMK が待ち時間を計り始めず、次の打鍵まで流れない
        // （process_combo.c の timer が 0 を「計っていない」の意味に使う）。試験は 0 を避けて始める
        {
            ::testing::NiceMock<TestDriver> driver;
            idle_for(10);
        }
        for (const Phys& p : ALL) {
            for (uint8_t layer = BASE; layer <= COMBO_REF; layer++) {
                uint16_t code = KC_TRNS;
                if (layer == BASE) {
                    code = p.base;
                } else if (layer == ONISHI) {
                    code = p.onishi;
                } else if (layer == NUM && same(p, P_J)) {
                    code = KC_P4;
                } else if (layer == NAVI && same(p, P_J)) {
                    code = KC_LEFT;
                } else if (layer == ADJUST) {
                    code = same(p, P_Y) ? TO(BASE) : same(p, P_U) ? TO(ONISHI) : KC_NO;
                } else if (layer == COMBO_REF && p.in_combo) {
                    code = p.base;
                }
                add_key(KeymapKey(layer, p.col, p.row, code));
            }
        }
    }

    KeymapKey key(const Phys& p) {
        return KeymapKey(BASE, p.col, p.row, p.base);
    }

    void press(const Phys& p) {
        key(p).press();
        run_one_scan_loop();
    }

    void release(const Phys& p) {
        key(p).release();
        run_one_scan_loop();
    }

    // 2つをほぼ同時に押して離す
    void chord(const Phys& a, const Phys& b) {
        press(a);
        press(b);
        release(a);
        release(b);
    }

    // num＋記号の親指で Adjust に入り、U（大西）か Y（QWERTY）を叩く
    void switch_layout(TestDriver& driver, const Phys& which) {
        EXPECT_NO_REPORT(driver);
        press(P_NUM);
        press(P_SYM);
        press(which);
        release(which);
        release(P_SYM);
        release(P_NUM);
        idle_for(IDLE);
        VERIFY_AND_CLEAR(driver);
    }
};

// ---- QWERTY ----

TEST_F(Kb7, qwerty_eisu_kana_esc) {
    TestDriver driver;
    InSequence s;

    EXPECT_REPORT(driver, (KC_LNG2));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_S, P_F);
    EXPECT_REPORT(driver, (KC_LNG1));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_J, P_L);
    EXPECT_REPORT(driver, (KC_ESC));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_W, P_R);
    VERIFY_AND_CLEAR(driver);
}

// 大西用の位置（X+V、M+.）は、QWERTY では普通の文字
TEST_F(Kb7, qwerty_onishi_positions_are_plain_keys) {
    TestDriver driver;
    InSequence s;

    EXPECT_REPORT(driver, (KC_X));
    EXPECT_REPORT(driver, (KC_X, KC_V));
    EXPECT_REPORT(driver, (KC_V));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_X, P_V);
    EXPECT_REPORT(driver, (KC_M));
    EXPECT_REPORT(driver, (KC_M, KC_DOT));
    EXPECT_REPORT(driver, (KC_DOT));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_M, P_DOT);
    VERIFY_AND_CLEAR(driver);
}

TEST_F(Kb7, qwerty_modifier_combos) {
    TestDriver driver;
    InSequence s;

    EXPECT_REPORT(driver, (KC_LGUI));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_NUM, P_S);
    EXPECT_REPORT(driver, (KC_LCTL));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_SYM, P_S);
    EXPECT_REPORT(driver, (KC_LALT));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_SPC, P_S);
    EXPECT_REPORT(driver, (KC_RGUI));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_NAVI, P_L);
    EXPECT_REPORT(driver, (KC_LCTL));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_BSPC, P_L);
    EXPECT_REPORT(driver, (KC_RALT));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_ENT, P_L);
    VERIFY_AND_CLEAR(driver);
}

// QWERTY には 150ms の条件が無い。文字を打った直後でもコンボが効く
TEST_F(Kb7, qwerty_combo_right_after_typing) {
    TestDriver driver;
    InSequence s;

    EXPECT_REPORT(driver, (KC_T));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_ESC));
    EXPECT_EMPTY_REPORT(driver);
    press(P_T);
    release(P_T);
    chord(P_W, P_R);
    VERIFY_AND_CLEAR(driver);
}

// 右端の列の Enter・BS は、L と一緒に押しても修飾キーにならない
TEST_F(Kb7, edge_enter_and_bspc_are_not_combo_keys) {
    TestDriver driver;
    InSequence s;

    EXPECT_REPORT(driver, (KC_ENT));
    EXPECT_REPORT(driver, (KC_ENT, KC_L));
    EXPECT_REPORT(driver, (KC_L));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_ENT_EDGE, P_L);
    EXPECT_REPORT(driver, (KC_BSPC));
    EXPECT_REPORT(driver, (KC_BSPC, KC_L));
    EXPECT_REPORT(driver, (KC_L));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_BSPC_EDGE, P_L);
    VERIFY_AND_CLEAR(driver);
}

// num は、叩くと ESC、押したままで num の層
TEST_F(Kb7, num_thumb_tap_and_hold) {
    TestDriver driver;
    InSequence s;

    EXPECT_REPORT(driver, (KC_ESC));
    EXPECT_EMPTY_REPORT(driver);
    press(P_NUM);
    release(P_NUM);
    idle_for(IDLE);
    VERIFY_AND_CLEAR(driver);

    EXPECT_REPORT(driver, (KC_P4));
    EXPECT_EMPTY_REPORT(driver);
    press(P_NUM);
    idle_for(IDLE);
    press(P_J);
    release(P_J);
    release(P_NUM);
    VERIFY_AND_CLEAR(driver);
}

// ESC・英数・かなは、ほかの層を押している間は効かない
TEST_F(Kb7, no_esc_combo_on_num_layer) {
    TestDriver driver;
    InSequence s;

    EXPECT_REPORT(driver, (KC_W));
    EXPECT_REPORT(driver, (KC_W, KC_R));
    EXPECT_REPORT(driver, (KC_R));
    EXPECT_EMPTY_REPORT(driver);
    press(P_NUM);
    idle_for(IDLE);
    EXPECT_EQ(get_highest_layer(layer_state), NUM);
    chord(P_W, P_R);
    release(P_NUM);
    VERIFY_AND_CLEAR(driver);
}

// 修飾キーのコンボは、ほかの層を押している間も効く（Navi を押したまま num＋S → GUI＋←）
TEST_F(Kb7, modifier_combo_on_navi_layer) {
    TestDriver driver;
    InSequence s;

    EXPECT_REPORT(driver, (KC_LGUI));
    EXPECT_REPORT(driver, (KC_LGUI, KC_LEFT));
    EXPECT_REPORT(driver, (KC_LGUI));
    EXPECT_EMPTY_REPORT(driver);
    press(P_NAVI);
    idle_for(IDLE);
    press(P_NUM);
    press(P_S);
    idle_for(IDLE);
    press(P_J);
    release(P_J);
    release(P_S);
    release(P_NUM);
    release(P_NAVI);
    VERIFY_AND_CLEAR(driver);
}

// ---- 切り替え ----

TEST_F(Kb7, switch_to_onishi_and_back) {
    TestDriver driver;

    switch_layout(driver, P_U);
    EXPECT_EQ(get_highest_layer(layer_state), ONISHI);
    {
        InSequence s;
        EXPECT_REPORT(driver, (KC_I));
        EXPECT_EMPTY_REPORT(driver);
        EXPECT_REPORT(driver, (KC_D));
        EXPECT_EMPTY_REPORT(driver);
        press(P_S);
        release(P_S);
        press(P_M);
        release(P_M);
        idle_for(IDLE);
        VERIFY_AND_CLEAR(driver);
    }

    switch_layout(driver, P_Y);
    EXPECT_EQ(get_highest_layer(layer_state), BASE);
    {
        InSequence s;
        EXPECT_REPORT(driver, (KC_S));
        EXPECT_EMPTY_REPORT(driver);
        press(P_S);
        release(P_S);
        VERIFY_AND_CLEAR(driver);
    }
}

// 大西のまま、記号などの層がその上に重なり、離すと大西に戻る
TEST_F(Kb7, onishi_stays_under_other_layers) {
    TestDriver driver;

    switch_layout(driver, P_U);
    InSequence s;
    EXPECT_REPORT(driver, (KC_P4));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_T));
    EXPECT_EMPTY_REPORT(driver);
    press(P_NUM);
    idle_for(IDLE);
    press(P_J);
    release(P_J);
    release(P_NUM);
    idle_for(IDLE);
    press(P_J);
    release(P_J);
    VERIFY_AND_CLEAR(driver);
}

// ---- 大西 ----

// 英数・かなは1段下（X+V、D+J）。QWERTY の位置（S+F、J+L）は io・ts と打てる
TEST_F(Kb7, onishi_eisu_kana) {
    TestDriver driver;

    switch_layout(driver, P_U);
    InSequence s;

    EXPECT_REPORT(driver, (KC_LNG2));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_X, P_V);
    idle_for(IDLE);
    EXPECT_REPORT(driver, (KC_LNG1));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_M, P_DOT);
    idle_for(IDLE);
    VERIFY_AND_CLEAR(driver);

    EXPECT_REPORT(driver, (KC_I));
    EXPECT_REPORT(driver, (KC_I, KC_O));
    EXPECT_REPORT(driver, (KC_O));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_S, P_F);
    idle_for(IDLE);
    EXPECT_REPORT(driver, (KC_T));
    EXPECT_REPORT(driver, (KC_T, KC_S));
    EXPECT_REPORT(driver, (KC_S));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_J, P_L);
    VERIFY_AND_CLEAR(driver);
}

// 英数・かなには 150ms の条件が無い。文字の直後でも効く
TEST_F(Kb7, onishi_eisu_right_after_typing) {
    TestDriver driver;

    switch_layout(driver, P_U);
    InSequence s;
    EXPECT_REPORT(driver, (KC_DOT));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_LNG2));
    EXPECT_EMPTY_REPORT(driver);
    press(P_T);
    release(P_T);
    chord(P_X, P_V);
    VERIFY_AND_CLEAR(driver);
}

// ESC（W+R の位置）は、間が空いていれば効く。文字の直後（150ms 未満）は l と , になる
TEST_F(Kb7, onishi_esc_needs_idle) {
    TestDriver driver;

    switch_layout(driver, P_U);
    InSequence s;

    EXPECT_REPORT(driver, (KC_ESC));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_W, P_R);
    idle_for(IDLE);
    VERIFY_AND_CLEAR(driver);

    EXPECT_REPORT(driver, (KC_DOT));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_L));
    EXPECT_REPORT(driver, (KC_L, KC_COMM));
    EXPECT_REPORT(driver, (KC_COMM));
    EXPECT_EMPTY_REPORT(driver);
    press(P_T);
    release(P_T);
    idle_for(100);
    chord(P_W, P_R);
    VERIFY_AND_CLEAR(driver);
}

// 修飾キーのコンボも同じ。t のあとすぐの i＋Space は、Alt ではなく「i 」になる
TEST_F(Kb7, onishi_modifier_combo_needs_idle) {
    TestDriver driver;

    switch_layout(driver, P_U);
    InSequence s;

    EXPECT_REPORT(driver, (KC_LALT));
    EXPECT_EMPTY_REPORT(driver);
    chord(P_S, P_SPC);
    idle_for(IDLE);
    VERIFY_AND_CLEAR(driver);

    EXPECT_REPORT(driver, (KC_T));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_I));
    EXPECT_REPORT(driver, (KC_I, KC_SPC));
    EXPECT_REPORT(driver, (KC_SPC));
    EXPECT_EMPTY_REPORT(driver);
    press(P_J);
    release(P_J);
    idle_for(100);
    chord(P_S, P_SPC);
    idle_for(IDLE);
    VERIFY_AND_CLEAR(driver);

    // 150ms を過ぎていれば効く
    EXPECT_REPORT(driver, (KC_T));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_LALT));
    EXPECT_EMPTY_REPORT(driver);
    press(P_J);
    release(P_J);
    idle_for(160);
    chord(P_S, P_SPC);
    VERIFY_AND_CLEAR(driver);
}

// 修飾キーや層のキーは「直前の打鍵」に数えない（Shift を押してすぐの num＋S は GUI になる）
TEST_F(Kb7, onishi_layer_keys_do_not_count_as_typing) {
    TestDriver driver;

    switch_layout(driver, P_U);
    InSequence s;
    EXPECT_REPORT(driver, (KC_LGUI));
    EXPECT_EMPTY_REPORT(driver);
    press(P_NAVI);
    release(P_NAVI);
    idle_for(60);
    chord(P_NUM, P_S);
    VERIFY_AND_CLEAR(driver);
}
