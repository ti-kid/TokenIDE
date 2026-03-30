#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace tokenide {

/// 2D sprite with drawing primitives. Used by the hex sprite editor.
/// Supports variable bit depth (1bpp monochrome, 4bpp color, 8bpp color).
class Sprite {
public:
    Sprite();
    Sprite(int width, int height, int bits_per_pixel = 1);

    /// Resize the sprite
    void resize(int width, int height);

    /// Clear all pixels to a given color index
    void clear(uint8_t color = 0);

    // Accessors
    int width() const { return width_; }
    int height() const { return height_; }
    int bits_per_pixel() const { return bpp_; }

    /// Get/set pixel color index
    uint8_t get_pixel(int x, int y) const;
    void set_pixel(int x, int y, uint8_t color);

    /// Drawing primitives
    void draw_line(int x0, int y0, int x1, int y1, uint8_t color);
    void draw_rect(int x, int y, int w, int h, uint8_t color, bool filled = false);
    void draw_ellipse(int cx, int cy, int rx, int ry, uint8_t color, bool filled = false);
    void draw_circle(int cx, int cy, int r, uint8_t color, bool filled = false);
    void flood_fill(int x, int y, uint8_t color);

    /// Export to hex string (for TI-BASIC Hex() commands)
    std::string to_hex_string() const;

    /// Import from hex string
    bool from_hex_string(const std::string& hex, int width, int height);

    /// Get raw pixel data
    const std::vector<uint8_t>& raw_data() const { return pixels_; }

    /// Shift operations
    void shift_left(int amount = 1);
    void shift_right(int amount = 1);
    void shift_up(int amount = 1);
    void shift_down(int amount = 1);

    /// Flip operations
    void flip_horizontal();
    void flip_vertical();

    /// Invert colors (for 1bpp)
    void invert();

private:
    int width_ = 0;
    int height_ = 0;
    int bpp_ = 1;
    std::vector<uint8_t> pixels_; // One byte per pixel (unpacked for simplicity)
};

} // namespace tokenide
