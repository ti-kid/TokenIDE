#pragma once
#include "var8x.h"
#include <cstdint>
#include <vector>

namespace tokenide {

/// Black-and-white picture variable (96x64, 1bpp)
class Pic8x : public Var8x {
public:
    static constexpr int WIDTH = 96;
    static constexpr int HEIGHT = 64;
    static constexpr int DATA_SIZE = (WIDTH / 8) * HEIGHT; // 768 bytes

    Pic8x();

    /// Get pixel at (x, y). Returns true if set (black).
    bool get_pixel(int x, int y) const;

    /// Set pixel at (x, y)
    void set_pixel(int x, int y, bool on);

    /// Get raw bitmap data (1bpp, MSB first, row-major)
    const std::vector<uint8_t>& bitmap() const { return data_; }

    /// Initialize blank picture
    void clear();

protected:
    bool on_read(const uint8_t* var_data, size_t var_len) override;
};

/// Color picture variable for TI-84+CSE (265x165, 4bpp, 16-color palette)
class Pic8xC : public Var8x {
public:
    static constexpr int WIDTH = 265;
    static constexpr int HEIGHT = 165;

    Pic8xC();

    /// Get color index at (x, y)
    uint8_t get_pixel(int x, int y) const;

    /// Set color index at (x, y)
    void set_pixel(int x, int y, uint8_t color_index);

    /// Get the 16-color palette (RGB565 values)
    const std::vector<uint16_t>& palette() const { return palette_; }

    void clear();

protected:
    bool on_read(const uint8_t* var_data, size_t var_len) override;
    std::vector<uint8_t> on_write() const override;

private:
    std::vector<uint16_t> palette_;
    std::vector<uint8_t> pixels_; // 4bpp packed pixel data
};

/// Color image for TI-84+CE (133x83, RGB565)
class Image8xC : public Var8x {
public:
    static constexpr int WIDTH = 133;
    static constexpr int HEIGHT = 83;

    Image8xC();

    /// Get pixel as RGB565
    uint16_t get_pixel(int x, int y) const;

    /// Set pixel as RGB565
    void set_pixel(int x, int y, uint16_t rgb565);

    void clear();

    /// Convert RGB565 to RGB888
    static void rgb565_to_rgb(uint16_t c, uint8_t& r, uint8_t& g, uint8_t& b);

    /// Convert RGB888 to RGB565
    static uint16_t rgb_to_rgb565(uint8_t r, uint8_t g, uint8_t b);

protected:
    bool on_read(const uint8_t* var_data, size_t var_len) override;
    std::vector<uint8_t> on_write() const override;

private:
    std::vector<uint16_t> pixels_; // RGB565 pixel data
};

} // namespace tokenide
