/**
 * @file System/UI/Core/UICore.h
 * @brief UI core display, window, and console implementation
 */

#pragma once

#include "UI_Config.h"
#include "UI_Language.h"
#include "cjk_font.h"
#include "font_ascii.h"

#ifdef __cplusplus

extern "C" uint8_t __emergency_fb_start[];
extern "C" uint8_t __emergency_fb_end[];

typedef struct UI_Rect {
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
} UI_Rect;

class UI_Display {
private:
    uint8_t *disp_buf;
    bool disp_buf_owned;
    int disp_w, disp_h;
    void (*drawf)(uint8_t *buf, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1);
    inline void buf_set(uint32_t x, uint32_t y, uint8_t c) {
        if (disp_buf != nullptr) {
            if ((x < this->disp_w) && (y < this->disp_h))
                this->disp_buf[x + y * this->disp_w] = c;
        }
    }

public:
    UI_Display(int display_width, int display_height, void (*drawf)(uint8_t *buf, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1)) {
        printf("Create UI Display.\n");
        this->disp_buf = (uint8_t *)pvPortMalloc(display_width * display_height);
        this->disp_buf_owned = (this->disp_buf != nullptr);
        this->drawf = drawf;
        this->disp_w = display_width;
        this->disp_h = display_height;
        if (this->disp_buf != nullptr) {
            memset(this->disp_buf, 0xff, display_width * display_height);
            this->drawf(this->disp_buf, 0, 0, this->disp_w - 1, this->disp_h - 1);
        }
    }

    void emergencyBuffer() {
        disp_buf = __emergency_fb_start;
        disp_buf_owned = false;
    }

    void releaseBuffer() {
        if ((disp_buf != nullptr) && disp_buf_owned) {
            vPortFree(disp_buf);
        }
        disp_buf = NULL;
        disp_buf_owned = false;
    }

    void restoreBuffer() {
        if (disp_buf == nullptr) {
            this->disp_buf = (uint8_t *)pvPortMalloc(disp_w * disp_h);
            this->disp_buf_owned = (this->disp_buf != nullptr);
        }
    }

    void draw_point(uint32_t x, uint32_t y, uint8_t c) {
        buf_set(x, y, c);
        this->drawf(&this->disp_buf[y * this->disp_w], 0, y, this->disp_w - 1, y);
    }
    void draw_line(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, uint8_t c) {
        if (y0 == y1) {
            for (int x = x0; x <= x1; x++) {
                buf_set(x, y0, c);
            }
            goto draw_fin;
        }
        if (x0 == x1) {
            for (int y = y0; y <= y1; y++) {
                buf_set(x0, y, c);
            }
            goto draw_fin;
        }

        int x;
        int y;
        int dx;
        int dy;
        int e;
        dx = x1 - x0;
        dy = y1 - y0;
        e = -dx;
        x = x0;
        y = y0;
        for (int i = 0; i < dx; i++) {
            buf_set(x, y, c);
            x++;
            e += 2 * dy;
            if (e >= 0) {
                y++;
                e -= 2 * dx;
            }
        }
    draw_fin:
        this->drawf(&this->disp_buf[y0 * this->disp_w], 0, y0, this->disp_w - 1, y1);
    }
    void draw_box(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, int16_t borderColor, int16_t fillColor) {
        if (fillColor != -1) {
            for (int y = y0; y <= y1; y++) {
                draw_line(x0, y, x1, y, fillColor);
            }
        }
        if (borderColor != -1) {
            draw_line(x0, y0, x1, y0, borderColor);
            draw_line(x0, y1, x1, y1, borderColor);

            draw_line(x0, y0, x0, y1, borderColor);
            draw_line(x1, y0, x1, y1, borderColor);
        }
    }

    void draw_bmp(char *src, uint32_t x0, uint32_t y0, uint32_t w, uint32_t h) {
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                buf_set(x0 + x, y0 + y, src[x + y * w]);
            }
        }

        this->drawf(&this->disp_buf[y0 * this->disp_w], 0, y0, this->disp_w - 1, y0 + h);
    }

    void draw_char_ascii(uint32_t x0, uint32_t y0, char ch, uint8_t fontSize, uint8_t fg, int16_t bg) {
        int font_w = 0;
        int font_h = 0;
        const unsigned char *pCh = nullptr;
        unsigned int x = 0;
        unsigned int y = 0;
        unsigned int i = 0;
        unsigned int j = 0;

        if ((ch < ' ') || (ch > '~' + 1)) {
            return;
        }

        switch (fontSize) {
        case 8:
            font_w = 8;
            font_h = 8;
            pCh = VGA_Ascii_5x8 + (ch - ' ') * font_h;
            break;

        case 12:
            font_w = 8;
            font_h = 12;
            pCh = VGA_Ascii_6x12 + (ch - ' ') * font_h;
            break;

        case 16:
            font_w = 8;
            font_h = 16;
            pCh = VGA_Ascii_8x16 + (ch - ' ') * font_h;
            break;

        default:
            return;
        }
        char pix = 0;
        while (y < font_h) {
            while (x < font_w) {
                pix = ((*pCh << x) & 0x80U);
                if (pix != 0u) {
                    buf_set(x0 + x, y0 + y, fg);
                } else {
                    if (bg != -1) {
                        buf_set(x0 + x, y0 + y, bg);
                    }
                }
                x++;
            }
            x = 0;
            y++;
            pCh++;
        }

        this->drawf(&this->disp_buf[y0 * this->disp_w], 0, y0, this->disp_w - 1, y0 + font_h - 1);
    }
    /// Render one 16x16 CJK glyph (32 bytes, MSB-left, 2 bytes/row) for a
    /// Unicode code point. Code points absent from the compact table fall back
    /// to an all-zero (blank) cell; by construction every CJK character the UI
    /// uses is present (the table is generated from UI_Chinese.h).
    void draw_char_cjk16(uint32_t x0, uint32_t y0, uint32_t cp, uint8_t fg, int16_t bg) {
        static const uint8_t tofu[32] = {0};
        const uint8_t *font_data = cjkfont::glyph(cp);
        if (font_data == nullptr) {
            font_data = tofu;
        }

        int x = x0;
        int y = y0;

        for (int i = 0; i < 32; i += 2) {
            uint8_t pix = font_data[i];
            for (int t = 0; t < 8; t++) {
                if ((pix & 0x80) != 0) {
                    buf_set(x, y, fg);
                } else {
                    if (bg != -1)
                        buf_set(x, y, bg);
                }
                ++x;
                pix <<= 1;
            }

            pix = font_data[i + 1];
            for (int t = 0; t < 8; t++) {
                if ((pix & 0x80) != 0) {
                    buf_set(x, y, fg);
                } else {
                    if (bg != -1)
                        buf_set(x, y, bg);
                }
                ++x;
                pix <<= 1;
            }

            x = x0;
            y++;
        }
        this->drawf(&this->disp_buf[y0 * this->disp_w], 0, y0, this->disp_w - 1, y0 + 16);
    }

    /// Draw a UTF-8 string: ASCII via draw_char_ascii (advance 8 px at size 16,
    /// else 6 px), CJK via draw_char_cjk16 (advance 16 px). Returns the end x so
    /// callers can chain "label + value" without hand-computing offsets.
    int draw_text(uint32_t x0, uint32_t y0, uint8_t fontSize, uint8_t fg, int16_t bg, const char *s) {
        const char *p = s;
        uint32_t x = x0;
        while (*p != '\0') {
            uint32_t cp = cjkfont::utf8_next(p);
            if (cp < 0x80) {
                draw_char_ascii(x, y0, (char)cp, fontSize, fg, bg);
                x += fontSize == 16 ? 8 : 6;
            } else {
                draw_char_cjk16(x, y0, cp, fg, bg);
                x += 16;
            }
            if (x > (uint32_t)disp_w) {
                break;
            }
        }
        return (int)x;
    }
    ~UI_Display() {
        vPortFree(this->disp_buf);
    }
};

class UI_Window {
private:
    /* data */

    uint32_t width;
    uint32_t height;
    uint32_t x0;
    uint32_t y0;

    char *title = NULL;
    char *sub_title = NULL;
    UI_Window *parent = NULL;
    UI_Window *child = NULL;

    //    class UI_Widget *widget_chains = NULL;

    bool funcKey_enable;
    char funcKey[6][FUNCKEY_ITEM_MAX_CHAR + 1];

public:
    class UI_Widget *widget_focus = NULL;

    uint32_t content_x0;
    uint32_t content_y0;
    uint32_t content_width;
    uint32_t content_height;

    UI_Display *disp;

    UI_Window(UI_Window *parent, UI_Window *child, const char *title, UI_Display *disp, uint32_t x0, uint32_t y0, uint32_t w, uint32_t h) {

        this->x0 = x0;
        this->y0 = y0;
        this->width = w;
        this->height = h;
        this->parent = parent;
        this->child = child;
        this->disp = disp;
        memset(this->funcKey, 0, sizeof(this->funcKey));
        if (title != nullptr) {
            size_t title_len = strlen(title) + 1;
            this->title = (char *)pvPortMalloc(title_len);
            if (this->title != nullptr) {
                memcpy(this->title, title, title_len);
            }
            this->content_x0 = x0 + 1;
            this->content_y0 = y0 + WIN_DEFAULT_FONTSIZE - 3;
            this->content_width = w - 1;
            this->content_height = h - 1;
        } else {
            this->content_x0 = x0 + 1;
            this->content_y0 = y0 + 1;
            this->content_width = w - 1;
            this->content_height = h - 1;
        }

        refreshWindow();
    };

    void refreshTitle() {
        disp->draw_box(x0 + 1, y0, x0 + width, y0 + WIN_DEFAULT_FONTSIZE - 3, WIN_DEFAULT_BORDER_COLOR, WIN_DEFAULT_TITLE_BG_COLOR);
        if (this->title != nullptr) {
            disp->draw_text(x0 + 1, y0, WIN_DEFAULT_FONTSIZE, WIN_DEFAULT_TITLE_FONT_COLOR, WIN_DEFAULT_TITLE_BG_COLOR, this->title);
        }
        // disp->draw_line(x0, WIN_DEFAULT_FONTSIZE, x0 + width, WIN_DEFAULT_FONTSIZE, WIN_DEFAULT_BORDER_COLOR);
    }

    void refreshFuncKeyBar() {
        if (funcKey_enable) {
            uint32_t item_w = FUNCKEY_BAR_WIDTH / 6;

            disp->draw_box(FUNCKEY_BAR_X, FUNCKEY_BAR_Y, FUNCKEY_BAR_WIDTH, FUNCKEY_BAR_Y + FUNCKEY_FONTSIZE, FUNCKEY_BAR_BG_COLOR, FUNCKEY_BAR_BG_COLOR);

            for (int i = 1; i < 6; i++) {
                disp->draw_box(i * item_w, FUNCKEY_BAR_Y, i * item_w, FUNCKEY_BAR_Y + FUNCKEY_FONTSIZE - 1, 255 - FUNCKEY_BAR_BG_COLOR, 255 - FUNCKEY_BAR_BG_COLOR);
            }

            for (int i = 0; i < 6; i++) {
                if (this->funcKey[i][0] != 0u) {
                    // The old GBK build centered each label with "%*s" in a field
                    // of (3 + gbkBytes/2), i.e. leading spaces = 3 - gbkBytes/2,
                    // where a CJK char was 2 GBK bytes. Recompute that GBK byte
                    // length from the UTF-8 source (ASCII = 1, CJK lead = 2) so
                    // label positions stay pixel-identical to before.
                    int gbkBytes = 0;
                    for (const char *q = this->funcKey[i]; *q != 0; ++q) {
                        unsigned char uc = (unsigned char)*q;
                        if (uc < 0x80) {
                            gbkBytes += 1;
                        } else if ((uc & 0xC0) != 0x80) {
                            gbkBytes += 2;
                        }
                    }
                    int pad = 3 - gbkBytes / 2;
                    char fkbuf[32];
                    int n = 0;
                    for (; n < pad && n < (int)sizeof(fkbuf) - 1; n++) {
                        fkbuf[n] = ' ';
                    }
                    for (const char *q = this->funcKey[i]; (*q != 0) && (n < (int)sizeof(fkbuf) - 1); ++q) {
                        fkbuf[n++] = *q;
                    }
                    fkbuf[n] = '\0';
                    disp->draw_text(i * item_w, FUNCKEY_BAR_Y, FUNCKEY_FONTSIZE, 255 - FUNCKEY_BAR_BG_COLOR, -1, fkbuf);
                }
            }
        }
    }

    void refreshWindow() {
        disp->draw_box(0, 0, width - 2, height - 1, WIN_DEFAULT_BORDER_COLOR, WIN_DEFAULT_BG_COLOR);
        refreshTitle();
        refreshFuncKeyBar();
    }

    /**
        virtual int winSelfKeyMessage(uint32_t key, int state) {
            return 0;
        }

        int winKeyMessage(uint32_t key, int state);
        */

    void enableFuncKey(bool enable) {
        if (this->content_y0 + this->content_height >= FUNCKEY_BAR_Y) {
            this->content_height = FUNCKEY_BAR_Y - WIN_DEFAULT_FONTSIZE;
            this->height = this->content_height + 1;
            printf("Decrease H:%d\n", this->content_height);
        }
        funcKey_enable = enable;
        refreshFuncKeyBar();
    }

    void setFuncKeys(const char *list) {
        int i = 0;
        int j = 0;
        int ind = 0;
        memset(this->funcKey, 0, sizeof(this->funcKey));
        while ((list[i] != 0u) && (ind < 6)) {
            if (list[i] != '|') {
                this->funcKey[ind][j++] = list[i++];
                if (j >= FUNCKEY_ITEM_MAX_CHAR) {
                    this->funcKey[ind][j] = '\0';
                    while (((list[i]) != 0u) && (list[i] != '|')) {
                        i++;
                    }
                }
            } else {
                this->funcKey[ind][j] = '\0';
                ind++;
                j = 0;
                i++;
            }
        }
        refreshFuncKeyBar();

        // for (int i = 0; i < 6; i++) {
        //     printf("bar[%d]:%s\n", i, funcKey[i]);
        // }
    }

    // void addWidget(class UI_Widget *widget);
    // void setFocusWidget(class UI_Widget *widget);
    //  void widgetFocusNext();
    //  void widgetFocusPrev();

    ~UI_Window() {
        vPortFree(this->title);
    };
};

class UI_Msgbox {
private:
    uint32_t x0;
    uint32_t y0;
    uint32_t width;
    uint32_t height;
    uint32_t text_x0;
    uint32_t text_y0;

    char *title;
    char *text;

    UI_Display *disp;

public:
    UI_Msgbox(UI_Display *_disp, uint32_t _x0, uint32_t _y0, uint32_t _width, uint32_t _height, const char *_title, const char *_text) {
        this->disp = _disp;

        this->x0 = _x0;
        this->y0 = _y0;
        this->width = _width;
        this->height = _height;

        const char *safe_title = (_title != nullptr) ? _title : "";
        const char *safe_text = (_text != nullptr) ? _text : "";
        size_t title_len = strlen(safe_title) + 1;
        size_t text_len = strlen(safe_text) + 1;
        this->title = (char *)calloc(title_len, sizeof(char));
        if (this->title != nullptr) {
            memcpy(this->title, safe_title, title_len);
        }
        this->text = (char *)calloc(text_len, sizeof(char));
        if (this->text != nullptr) {
            memcpy(this->text, safe_text, text_len);
        }

        const uint32_t initial_text_width = strlen(safe_text) * 8;
        this->text_x0 = this->x0 + ((initial_text_width < this->width) ? ((this->width - initial_text_width) / 2) : 0);
        this->text_y0 = this->y0 + this->height / 2;
    }

    ~UI_Msgbox() {
        free(this->title);
        free(this->text);
    }

    void refresh() {
        disp->draw_box(this->x0, this->y0, this->x0 + this->width, this->y0 + this->height, 0, 224);
        disp->draw_line(this->x0, this->y0 + 16, this->x0 + this->width, this->y0 + 16, 0);
        disp->draw_text(this->x0 + 4, this->y0 + 4, 12, 0, 224, (this->title != nullptr) ? this->title : "");
        disp->draw_text(this->text_x0, this->text_y0, 12, 0, 224, (this->text != nullptr) ? this->text : "");
    }

    bool show() {
        uint32_t key = 0;
        uint32_t keyVal = 0;
        uint32_t press = 0;
        vTaskDelay(20);
        do {
            key = ll_vm_check_key();
            press = key >> 16;
            keyVal = key & 0xFFFF;
            if (press == 0u) {
                vTaskDelay(20);
            }
        } while (press == 0u);
        if (keyVal == KEY_ENTER)
            return true;

        return false;
    }

    void setText(const char *_text) {
        const char *safe_text = (_text != nullptr) ? _text : "";
        size_t text_len = strlen(safe_text) + 1;
        char *new_text = (char *)pvPortRealloc(this->text, text_len);
        if (new_text != nullptr) {
            this->text = new_text;
            memcpy(this->text, safe_text, text_len);
        }
        const char *current_text = (this->text != nullptr) ? this->text : "";
        const uint32_t current_text_width = strlen(current_text) * 8;
        this->text_x0 = this->x0 + ((current_text_width < this->width) ? ((this->width - current_text_width) / 2) : 0);
        this->text_y0 = this->y0 + this->height / 2;
    }
};

#define FONTS 8
#define DISPY 13
#define DISPH 96
#define CONSH (DISPH / 8) /* 12 */
#if FONTS == 8
#define DISPX 2
#define DISPW 252
#define CONSW (DISPW / 6) /* 42 */
#else
#define DISPX 0
#define DISPW 256
#define CONSW (DISPW / 8) /* 32 */
#endif
struct SimpShell {
    struct ShellDispLine {
        char col[CONSW];
    } lin[CONSH];
    uint32_t cx, cy;        /// cursor position
    bool cursorBlink;       /// set true if cursor blink on
    bool cursor_displaying; /// set true if cursor displaying
    UI_Display *uidisp;     /// refer to main windows's ui display interface

    SimpShell(UI_Display *a_uidisp) {
        this->clear();
        cursorBlink = true;
        cursor_displaying = false;
        this->uidisp = a_uidisp;
    }

    /**
     * @brief refresh console screen
     * @note will not check if outside of console screen interface
     *
     */
    void refresh() {
        // uidisp->draw_box(DISPX, DISPY, DISPX + DISPW, DISPY + DISPH, -1, 255);
        for (int i = 0; i < CONSH; i++) {
                uidisp->draw_box(DISPX, DISPY + 8 * i, DISPX + DISPW, DISPY + 8 * (i+1), -1, 255);
            for (int j = 0; j < CONSW; j++) {
                uidisp->draw_char_ascii(DISPX + (FONTS == 8 ? 6 : 8) * j, DISPY + 8 * i, lin[i].col[j], FONTS, 0, 255);
            }
        }
        if (this->cursorBlink) {
            this->blink();
        }
    }

    /**
     * @brief refresh console screen area [x0,x1), [y0,y1)
     * @note will not check if outside of console screen interface or param out of console screen range
     * @param x0 start x pos
     * @param y0 start y pos
     * @param x1 end x pos
     * @param y1 end y pos
     */
    void refresh(const uint32_t &x0, const uint32_t &y0, const uint32_t &x1, const uint32_t &y1) {
        uidisp->draw_box(DISPX + (FONTS == 8 ? 6 : 8) * x0, DISPY + FONTS * y0, DISPX + (FONTS == 8 ? 6 : 8) * x1, DISPY + FONTS * y1, -1, 255);
        for (int i = 0; i < CONSH; i++) {
            for (int j = 0; j < CONSW; j++) {
                uidisp->draw_char_ascii(DISPX + (FONTS == 8 ? 6 : 8) * j, DISPY + FONTS * i, lin[i].col[j], FONTS, 0, 255);
            }
        }
        if (this->cursorBlink) {
            this->blink();
        }
    }

    /**
     * @brief clear console screen buffer
     * @note will not refresh console screen
     */
    void clear() {
        cx = cy = 0;
        memset(lin, 0, sizeof(lin));
    }

    /**
     * @brief set `cursorBlink`
     * @note will not refresh console screen
     */
    void setCursorBlink(const bool &target) {
        cursorBlink = target;
    }

    /**
     * @brief move console screen to above
     * @param y {{{ if set 0, will scroll screen only cursor out of screen range;
     * else will scroll screen (y) line to above
     * }}}
     * @note if param (y) invalid, will work formally as (y) set to the maximum
     * @return uint32_t scroll line counts
     */
    uint32_t scroll(uint32_t y) {
        if (y != 0u) {
            if (y > CONSH) {
                y = CONSH;
            }
            uint32_t i = 0;
            for (; i + y < CONSH; i++) {
                lin[i] = lin[i + y];
            }
            cy = i;
            for (; i < CONSH; i++) {
                memset(&lin[i], 0, sizeof(lin[i]));
            }
            this->refresh();
            return y;
        } else {
            if (cy >= CONSH) {
                this->scroll(1);
                return 1;
            }
            return 0;
        }
    }

    /**
     * @brief print a character to the cursor position
     * @note will not detect special characters
     * @param c chatachter
     */
    void put(const char &c) {
        lin[cy].col[cx] = c;
        cx++;
        if (cx >= CONSW) {
            cx = 0;
            cy++;
            this->scroll(0);
        }
    }

    /**
     * @brief print a null-terminated string to the cursor position
     * @note will detect special characters
     * @param s null-terminated string
     */
    void puts(const char *s) {
        while (s[0] != 0u) {
            if (s[0] == '\n') {
                if(this->cursor_displaying) this->blink();
                cy++;
                cx = 0;
                this->scroll(0);
            } else if (s[0] == '\b') {
                cx--;
                if (cx < 0) {
                    cx = CONSW - 1;
                    cy--;
                    if (cy < 0) {
                        cy = 0;
                        cx = 0;
                    }
                }
                lin[cy].col[cx] = 0;
            } else {
                put(s[0]);
            }
            s++;
        }
        this->refresh(0, cy, CONSW, cy);
    }

    /**
     * @brief print a null-terminated string to the terminal screen at the specified coordinates
     * @note will not handle special characters, the part of the string that exceeds the screen width will be ignored
     * @param y line
     * @param x column
     * @param s null-terminated string
     */
    void locate(const uint32_t &y, const uint32_t &x, const char *s) {
        for (uint32_t i = 0; (s[i] != 0u) && i + x < CONSW; i++) {
            lin[y].col[i + x] = s[i];
        }
    }

    /**
     * @brief cursor blinking
     */
    void blink() {
        if (!this->cursorBlink)
            return;
        cursor_displaying = !cursor_displaying;
        if (cursor_displaying) {
            uidisp->draw_line(DISPX + (FONTS == 8 ? 6 : 8) * cx, DISPY + FONTS * cy, DISPX + (FONTS == 8 ? 6 : 8) * cx, DISPY + FONTS * (cy + 1) - 1, 0);
        } else {
            uidisp->draw_line(DISPX + (FONTS == 8 ? 6 : 8) * cx, DISPY + FONTS * cy, DISPX + (FONTS == 8 ? 6 : 8) * cx, DISPY + FONTS * (cy + 1) - 1, 255);
            uidisp->draw_char_ascii(DISPX + (FONTS == 8 ? 6 : 8) * cx, DISPY + 8 * cy, lin[cy].col[cx], FONTS, 0, 255);
        }
    }
};
#undef DISPX
#undef DISPY
#undef DISPH
#undef DISPW
#undef CONSH
#undef CONSW
#undef FONTS

#endif
