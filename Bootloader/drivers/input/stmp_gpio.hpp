/**
 * @file Bootloader/drivers/input/stmp_gpio.hpp
 * @brief GPIO keyboard-matrix driver.
 */
#pragma once

#include "keyboard_up.h"   // Keys_t

class Keyboard {
public:
    static void gpioInit();
    static void scan();
    static bool isKeyDown(Keys_t key);
    static Keys_t getChangedKey();

private:
    // Group co-accessed .bss arrays into one aggregate for base+offset addressing.
    struct State {
        uint8_t key_matrix[5][11];
        uint8_t key_matrix_last[5][11];
    };
    static inline State st = {};
    static inline Keys_t ChangedKey = (Keys_t)255;

    [[gnu::always_inline]] static void set_row_line(int row_line);
    [[gnu::always_inline]] static unsigned int read_col_line(int col_line);
};
