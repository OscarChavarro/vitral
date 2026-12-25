#ifndef __VITRAL_FRAMEBUFFER_TEST_SUPPORT__
#define __VITRAL_FRAMEBUFFER_TEST_SUPPORT__

#include <cstdint>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferEvent.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferInput.h"

/**
A `Framebuffer` in memory for the tests of the framebuffer GUI: every native pixel is its color, and the text uses
a font of 8 x 16 cells whose characters are filled boxes. It keeps the texts drawn, so the tests can know what is
shown and where, and it leaves the operations with a default implementation as `Framebuffer` has them.
*/
class MemoryFramebuffer : public Framebuffer {
public:
    class DrawnText {
    public:
        std::string text;
        int x;
        int y;
        uint32_t color;
    };

    static const int FONT_WIDTH = 8;
    static const int FONT_HEIGHT = 16;

    MemoryFramebuffer(int w, int h, uint32_t background = 0x123456, int bits = 24)
        : columns(w), rows(h), depth(bits), pixels((size_t)w * h, background), nesting(0) { resetClip(); }

    int width() const override { return columns; }
    int height() const override { return rows; }
    int bitsPerPixel() const override { return depth; }
    int fontWidth() const override { return FONT_WIDTH; }
    int fontHeight() const override { return FONT_HEIGHT; }
    int textWidth(const char *text, int byteCount) const override {
        int characters = 0;
        for (int i = 0; text[i] && (byteCount < 0 || i < byteCount); i++) {
            characters += ((unsigned char)text[i] & 0xC0) != 0x80 ? 1 : 0;
        }
        return characters * FONT_WIDTH;
    }
    void setClip(int x, int y, int w, int h) override {
        clipLeft = x < 0 ? 0 : x;
        clipTop = y < 0 ? 0 : y;
        clipRight = x + w > columns ? columns : x + w;
        clipBottom = y + h > rows ? rows : y + h;
    }
    void resetClip() override { setClip(0, 0, columns, rows); }
    void pixel(int x, int y, uint32_t color) override {
        if (x >= clipLeft && y >= clipTop && x < clipRight && y < clipBottom) {
            pixels[(size_t)y * columns + x] = color;
        }
    }
    uint32_t nativePixel(int x, int y) const override { return pixels.at((size_t)y * columns + x); }
    void putNativePixel(int x, int y, uint32_t value) override { pixels.at((size_t)y * columns + x) = value; }
    void line(int x0, int y0, int x1, int y1, uint32_t color) override {
        int dx = std::abs(x1 - x0);
        int dy = -std::abs(y1 - y0);
        int error = dx + dy;
        while (true) {
            pixel(x0, y0, color);
            if (x0 == x1 && y0 == y1) {
                return;
            }
            int twice = 2 * error;
            if (twice >= dy) {
                error += dy;
                x0 += x0 < x1 ? 1 : -1;
            }
            if (twice <= dx) {
                error += dx;
                y0 += y0 < y1 ? 1 : -1;
            }
        }
    }
    void fillRectangle(int x, int y, int w, int h, uint32_t color) override {
        for (int row = 0; row < h; row++) {
            for (int column = 0; column < w; column++) {
                pixel(x + column, y + row, color);
            }
        }
    }
    void rectangle(int x, int y, int w, int h, uint32_t color) override {
        fillRectangle(x, y, w, 1, color);
        fillRectangle(x, y + h - 1, w, 1, color);
        fillRectangle(x, y, 1, h, color);
        fillRectangle(x + w - 1, y, 1, h, color);
    }
    void text(int x, int y, const char *text, uint32_t color) override {
        DrawnText drawn = {text, x, y, color};
        texts.push_back(drawn);
        int column = 0;
        for (int i = 0; text[i]; i++) {
            if (((unsigned char)text[i] & 0xC0) == 0x80) {
                continue;
            }
            if (text[i] != ' ') {
                fillRectangle(x + column * FONT_WIDTH + 1, y + 2, FONT_WIDTH - 2, 10, color);
            }
            column++;
        }
    }
    void beginDrawing() override { nesting++; }
    void endDrawing() override { nesting--; }

    // Changes the size, as a window that the user resizes, and clears the surface
    void resize(int w, int h, uint32_t background) {
        columns = w;
        rows = h;
        pixels.assign((size_t)w * h, background);
        resetClip();
    }
    const std::vector<uint32_t> &getPixels() const { return pixels; }
    // beginDrawing() calls without their endDrawing()
    int getNesting() const { return nesting; }
    std::vector<DrawnText> &getTexts() { return texts; }
    // The last time that a text was drawn, or null
    const DrawnText *find(const std::string &text) const {
        for (size_t i = texts.size(); i > 0; i--) {
            if (texts[i - 1].text == text) {
                return &texts[i - 1];
            }
        }
        return nullptr;
    }
    // How many pixels of a rectangle have a color
    int count(int x, int y, int w, int h, uint32_t color) const {
        int found = 0;
        for (int row = y; row < y + h; row++) {
            for (int column = x; column < x + w; column++) {
                found += nativePixel(column, row) == color ? 1 : 0;
            }
        }
        return found;
    }

private:
    int columns;
    int rows;
    int depth;
    std::vector<uint32_t> pixels;
    std::vector<DrawnText> texts;
    int nesting;
    int clipLeft;
    int clipTop;
    int clipRight;
    int clipBottom;
};

inline KeyEvent
keyOf(int keycode, char character = 0, int modifiers = 0) {
    KeyEvent key;
    key.setKeycode(keycode);
    key.setUnicodeId(character);
    key.setModifierMask(modifiers);
    return key;
}

inline FramebufferEvent
keyPress(int keycode, char character = 0, int modifiers = 0) {
    FramebufferEvent event;
    event.setType(FramebufferEvent::Type::KeyPressed);
    event.setKey(keyOf(keycode, character, modifiers));
    return event;
}

inline FramebufferEvent
mouse(FramebufferEvent::Type type, int x, int y, int button = 1, int clicks = 1, int modifiers = 0) {
    FramebufferEvent event;
    event.setType(type);
    event.getMouse().setX(x);
    event.getMouse().setY(y);
    event.getMouse().setButton(button);
    event.getMouse().setClicks(clicks);
    event.getMouse().setModifiers(modifiers);
    return event;
}

inline FramebufferEvent
press(int x, int y, int button = 1, int clicks = 1, int modifiers = 0) {
    return mouse(FramebufferEvent::Type::MousePressed, x, y, button, clicks, modifiers);
}

inline FramebufferEvent
release(int x, int y, int button = 1) {
    return mouse(FramebufferEvent::Type::MouseReleased, x, y, button);
}

inline FramebufferEvent
motion(int x, int y) {
    return mouse(FramebufferEvent::Type::MouseMoved, x, y, 0, 0);
}

inline FramebufferEvent
wheel(int x, int y, int rotation) {
    return mouse(FramebufferEvent::Type::MouseWheel, x, y, 0, rotation);
}

/**
An input that gives the events of a script and then ends. Each step makes its event when it is asked for, so it can
use the places that the dialog gave to its controls, and check what the previous events did.
*/
class ScriptedInput : public FramebufferInput {
public:
    typedef std::function<FramebufferEvent()> Step;

    ScriptedInput() : position(0) {}

    void add(const FramebufferEvent &event) {
        steps.push_back([event]() { return event; });
    }
    void add(const Step &step) { steps.push_back(step); }
    // Types an ASCII text
    void type(const std::string &text) {
        for (char c : text) {
            add(keyPress(KeyEvent::KEY_NONE, c));
        }
    }
    bool waitEvent(FramebufferEvent &event) override {
        if (position >= steps.size()) {
            return false;
        }
        event = steps[position++]();
        return true;
    }
    bool hasPointer() const override { return true; }
    // The steps not asked for: the dialog closed before them
    int pending() const { return (int)(steps.size() - position); }

private:
    std::vector<Step> steps;
    size_t position;
};

#endif
