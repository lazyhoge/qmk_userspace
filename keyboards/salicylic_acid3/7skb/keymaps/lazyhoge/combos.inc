// 7sKB のコンボ（Cornix の combos の写し）。keymap.c と、ホスト上の試験（tests/lazyhoge_7skb）の
// 両方から取り込む。先に quantum.h と layers.h を取り込んでおく

// Cornix の combos。ZMK の key-positions と同じく物理の位置で決めるので、キーは COMBO_REF の層の
// キーコード（BASE と同じ）で書く。どの層で効くかは下の combo_should_trigger で決める
_Static_assert(COMBO_REF == COMBO_ONLY_FROM_LAYER, "config.h の COMBO_ONLY_FROM_LAYER を COMBO_REF に合わせる");

enum combos {
    CB_ESC,     // W+R の位置 → ESC（大西では L+,）
    CB_EISU,    // S+F → 英数。QWERTY だけ
    CB_KANA,    // J+L → かな。QWERTY だけ
    CB_ON_EISU, // X+V → 英数。大西だけ（S+F の位置は大西で io になり、普通に打つ並びなので1段下げる）
    CB_ON_KANA, // M+. の位置（大西の D+J）→ かな。大西だけ（J+L の位置は大西で ts）
    CB_ADJUST,  // num＋記号 → Adjust（Cornix の adjust_thumbs）
    // 修飾キー（Cornix の gui・ctrl・alt の left・right）。親指＋S の位置・親指＋L の位置
    CB_LGUI, // num＋S
    CB_LCTL, // 記号＋S
    CB_LALT, // Space＋S
    CB_RGUI, // Navi＋L
    CB_RCTL, // BS＋L（Cornix も LCTRL）
    CB_RALT, // Enter＋L
};

const uint16_t PROGMEM combo_esc[]     = {KC_W, KC_R, COMBO_END};
const uint16_t PROGMEM combo_eisu[]    = {KC_S, KC_F, COMBO_END};
const uint16_t PROGMEM combo_kana[]    = {KC_J, KC_L, COMBO_END};
const uint16_t PROGMEM combo_on_eisu[] = {KC_X, KC_V, COMBO_END};
const uint16_t PROGMEM combo_on_kana[] = {KC_M, KC_DOT, COMBO_END};
const uint16_t PROGMEM combo_adjust[]  = {LT(NUM, KC_ESC), MO(SYM), COMBO_END};
const uint16_t PROGMEM combo_lgui[]    = {LT(NUM, KC_ESC), KC_S, COMBO_END};
const uint16_t PROGMEM combo_lctl[]    = {MO(SYM), KC_S, COMBO_END};
const uint16_t PROGMEM combo_lalt[]    = {KC_SPC, KC_S, COMBO_END};
const uint16_t PROGMEM combo_rgui[]    = {MO(NAVI), KC_L, COMBO_END};
const uint16_t PROGMEM combo_rctl[]    = {KC_BSPC, KC_L, COMBO_END};
const uint16_t PROGMEM combo_ralt[]    = {KC_ENT, KC_L, COMBO_END};

combo_t key_combos[] = {
    [CB_ESC]     = COMBO(combo_esc, KC_ESC),
    [CB_EISU]    = COMBO(combo_eisu, KC_LNG2),
    [CB_KANA]    = COMBO(combo_kana, KC_LNG1),
    [CB_ON_EISU] = COMBO(combo_on_eisu, KC_LNG2),
    [CB_ON_KANA] = COMBO(combo_on_kana, KC_LNG1),
    [CB_ADJUST]  = COMBO(combo_adjust, MO(ADJUST)),
    [CB_LGUI]    = COMBO(combo_lgui, KC_LGUI),
    [CB_LCTL]    = COMBO(combo_lctl, KC_LCTL),
    [CB_LALT]    = COMBO(combo_lalt, KC_LALT),
    [CB_RGUI]    = COMBO(combo_rgui, KC_RGUI),
    [CB_RCTL]    = COMBO(combo_rctl, KC_LCTL),
    [CB_RALT]    = COMBO(combo_ralt, KC_RALT),
};

// Cornix の require-prior-idle-ms = <150>（大西の層の ESC と修飾キーのコンボ）。
// ZMK と同じく、文字のキー（修飾キーと層のキー以外）を最後に押してからの間で測る
#define ONISHI_COMBO_IDLE_MS 150
static uint32_t last_typed;        // 文字のキーを最後に押した時刻
static bool     typed_just_before; // 今押したキーの直前 150ms のうちに、文字のキーを押していた

// コンボの処理より先に、すべての打鍵で呼ばれる
bool pre_process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        typed_just_before = timer_elapsed32(last_typed) < ONISHI_COMBO_IDLE_MS;
        if (!(IS_MODIFIER_KEYCODE(keycode) || IS_QK_MOMENTARY(keycode) || IS_QK_LAYER_TAP(keycode) || IS_QK_TO(keycode))) {
            last_typed = timer_read32();
        }
    }
    return true;
}

// Cornix の combos の layers と require-prior-idle-ms:
// - 英数・かな: QWERTY は S+F・J+L、大西は X+V・D+J。それぞれの層だけ
// - ESC: QWERTY と大西だけ。Adjust: QWERTY と大西だけ
// - 修飾キー: どの層でも効く
// - 大西の層の ESC と修飾キーは、直前の打鍵から 150ms 空いたときだけ（i のあとの Space のような
//   流し打ちが修飾キーに化けないように）
bool combo_should_trigger(uint16_t combo_index, combo_t *combo, uint16_t keycode, keyrecord_t *record) {
    // 離すときは、押したときに決まった状態のまま進める
    if (!record->event.pressed) {
        return true;
    }
    uint8_t layer = get_highest_layer(layer_state);
    switch (combo_index) {
        case CB_EISU:
        case CB_KANA:
            return layer == BASE;
        case CB_ON_EISU:
        case CB_ON_KANA:
            return layer == ONISHI;
        case CB_ADJUST:
            return layer <= ONISHI;
        case CB_ESC:
            if (layer > ONISHI) {
                return false;
            }
            break;
    }
    // 間を見るのは1つ目のキーだけ（ZMK と同じ）。combo->state が立っていれば2つ目なので通す
    return layer != ONISHI || combo->state || !typed_just_before;
}
