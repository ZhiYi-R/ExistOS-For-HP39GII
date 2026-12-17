#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "FreeRTOS.h"
#include "task.h"
#include "sys_llapi.h"
#include "SystemUI.h"
#include "../../System/Drivers/keyboard_gii39.h"
#include "../../System/UI/Core/UICore.h"

static uint32_t key_state;

extern const unsigned char VGA_Ascii_5x8[95 * 8] = {};
extern const unsigned char VGA_Ascii_6x12[95 * 12] = {};
extern const unsigned char VGA_Ascii_8x16[95 * 16] = {};

void *pvPortMalloc(size_t size) {
    return std::malloc(size);
}

void *pvPortRealloc(void *pointer, size_t size) {
    return std::realloc(pointer, size);
}

void vPortFree(void *pointer) {
    std::free(pointer);
}

void vTaskDelay(uint32_t) {}

uint32_t ll_vm_check_key(void) {
    return key_state;
}

static void stub_draw(uint8_t *, uint32_t, uint32_t, uint32_t, uint32_t) {}

static void test_window_title_and_long_message() {
    UI_Display display(256, 127, stub_draw);
    UI_Window window(nullptr, nullptr, "Title", &display, 0, 0, 256, 127);
    window.refreshTitle();

    UI_Msgbox message(&display, 16, 32, 224, 64, "Delete File", "Short");
    message.setText("Please wait while the system updates a much longer status message.");
    message.refresh();
}

static void test_draw_text_stops_at_display_boundary() {
    UI_Display display(256, 127, stub_draw);
    char payload[600];
    std::memset(payload, 'A', sizeof(payload) - 1);
    payload[sizeof(payload) - 1] = '\0';

    const int end_x = display.draw_text(0, 0, 12, 0, 255, payload);
    assert(end_x > 0);
    assert(end_x <= 256 + 6);
}

static void test_message_waits_for_key_press() {
    UI_Display display(256, 127, stub_draw);
    UI_Msgbox message(&display, 16, 32, 224, 64, "Confirm", "Press Enter");
    key_state = (1u << 16) | KEY_ENTER;
    assert(message.show());
    key_state = (1u << 16) | KEY_F1;
    assert(!message.show());
}

int main() {
    test_window_title_and_long_message();
    test_draw_text_stops_at_display_boundary();
    test_message_waits_for_key_press();
}
