/* Host test with SDL headers, -ffunction-sections -Wl,--gc-sections. */
#include <assert.h>
#include "../engine/input/dinput8_api.c"
#include "../engine/skse/se64_skse_key_edges64.h"

int main(void) {
    SeDInput8 input = {0};
    se_dinput8_set_key_observer(&input, se64_skse_note_keyboard64);
    SeInputDevice *keyboard = &input.devices[0];
    keyboard->refs = keyboard->kind = 1;
    for (int i = 0; i < 4; ++i) {
        SDL_KeyboardEvent e = {0};
        e.scancode = SDL_SCANCODE_F1 + i;
        e.type = SDL_EVENT_KEY_DOWN;
        key_event(&input, &e);
        assert(keyboard->keys[59+i] == 128 && se64_skse_last_down_kc64 == 59+i);
        e.type = SDL_EVENT_KEY_UP;
        key_event(&input, &e);
        assert(!keyboard->keys[59+i] && se64_skse_last_up_kc64 == 59+i);
        assert(se_dinput8_keymap(SDL_SCANCODE_1+i) == 2u+i);
    }
    uint8_t pad[16] = {0};
    pad[4] = 0x20;
    se64_skse_note_xinput_bytes64(pad);
    SDL_KeyboardEvent repeat = {0};
    repeat.type = SDL_EVENT_KEY_DOWN;
    repeat.scancode = SDL_SCANCODE_F1;
    repeat.repeat = 1;
    key_event(&input, &repeat);
    assert(se64_skse_last_down_kc64 == 271);
    pad[4] = 0;
    se64_skse_note_xinput_bytes64(pad);
    assert(se64_skse_last_up_kc64 == 271);
    puts("DirectInput keyboard edges and XInput BACK PASS");
}
