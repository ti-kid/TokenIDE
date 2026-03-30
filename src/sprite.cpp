#include "tokenide/sprite.h"
#include "tokenide/hex_helper.h"
#include <algorithm>
#include <cmath>
#include <stack>

namespace tokenide {

Sprite::Sprite() = default;

Sprite::Sprite(int width, int height, int bits_per_pixel)
    : width_(width), height_(height), bpp_(bits_per_pixel) {
    pixels_.assign(width * height, 0);
}

void Sprite::resize(int width, int height) {
    std::vector<uint8_t> new_pixels(width * height, 0);
    int copy_w = std::min(width, width_);
    int copy_h = std::min(height, height_);
    for (int y = 0; y < copy_h; ++y) {
        for (int x = 0; x < copy_w; ++x) {
            new_pixels[y * width + x] = pixels_[y * width_ + x];
        }
    }
    width_ = width;
    height_ = height;
    pixels_ = std::move(new_pixels);
}

void Sprite::clear(uint8_t color) {
    std::fill(pixels_.begin(), pixels_.end(), color);
}

uint8_t Sprite::get_pixel(int x, int y) const {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) return 0;
    return pixels_[y * width_ + x];
}

void Sprite::set_pixel(int x, int y, uint8_t color) {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) return;
    pixels_[y * width_ + x] = color;
}

// Bresenham's line algorithm
void Sprite::draw_line(int x0, int y0, int x1, int y1, uint8_t color) {
    int dx = std::abs(x1 - x0);
    int dy = -std::abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        set_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void Sprite::draw_rect(int x, int y, int w, int h, uint8_t color, bool filled) {
    if (filled) {
        for (int j = y; j < y + h; ++j)
            for (int i = x; i < x + w; ++i)
                set_pixel(i, j, color);
    } else {
        draw_line(x, y, x + w - 1, y, color);
        draw_line(x, y + h - 1, x + w - 1, y + h - 1, color);
        draw_line(x, y, x, y + h - 1, color);
        draw_line(x + w - 1, y, x + w - 1, y + h - 1, color);
    }
}

// Midpoint ellipse algorithm
void Sprite::draw_ellipse(int cx, int cy, int rx, int ry, uint8_t color, bool filled) {
    if (rx == 0 && ry == 0) {
        set_pixel(cx, cy, color);
        return;
    }

    int x = 0, y = ry;
    long rx2 = (long)rx * rx;
    long ry2 = (long)ry * ry;
    long two_rx2 = 2 * rx2;
    long two_ry2 = 2 * ry2;
    long px = 0;
    long py = two_rx2 * y;

    auto plot4 = [&](int px, int py) {
        if (filled) {
            draw_line(cx - px, cy + py, cx + px, cy + py, color);
            draw_line(cx - px, cy - py, cx + px, cy - py, color);
        } else {
            set_pixel(cx + px, cy + py, color);
            set_pixel(cx - px, cy + py, color);
            set_pixel(cx + px, cy - py, color);
            set_pixel(cx - px, cy - py, color);
        }
    };

    // Region 1
    long p = ry2 - rx2 * ry + rx2 / 4;
    while (px < py) {
        plot4(x, y);
        ++x;
        px += two_ry2;
        if (p < 0) {
            p += ry2 + px;
        } else {
            --y;
            py -= two_rx2;
            p += ry2 + px - py;
        }
    }

    // Region 2
    p = ry2 * (x * 2 + 1) * (x * 2 + 1) / 4 + rx2 * (y - 1) * (y - 1) - rx2 * ry2;
    while (y >= 0) {
        plot4(x, y);
        --y;
        py -= two_rx2;
        if (p > 0) {
            p += rx2 - py;
        } else {
            ++x;
            px += two_ry2;
            p += rx2 - py + px;
        }
    }
}

void Sprite::draw_circle(int cx, int cy, int r, uint8_t color, bool filled) {
    draw_ellipse(cx, cy, r, r, color, filled);
}

// Stack-based flood fill
void Sprite::flood_fill(int x, int y, uint8_t color) {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) return;
    uint8_t target = get_pixel(x, y);
    if (target == color) return;

    std::stack<std::pair<int, int>> stack;
    stack.push({x, y});

    while (!stack.empty()) {
        auto [cx, cy] = stack.top();
        stack.pop();

        if (cx < 0 || cx >= width_ || cy < 0 || cy >= height_) continue;
        if (get_pixel(cx, cy) != target) continue;

        set_pixel(cx, cy, color);
        stack.push({cx + 1, cy});
        stack.push({cx - 1, cy});
        stack.push({cx, cy + 1});
        stack.push({cx, cy - 1});
    }
}

std::string Sprite::to_hex_string() const {
    // Pack pixels into bits according to bpp
    std::string result;
    uint8_t current_byte = 0;
    int bits_in_byte = 0;

    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            uint8_t pixel = get_pixel(x, y);
            for (int b = bpp_ - 1; b >= 0; --b) {
                current_byte = (current_byte << 1) | ((pixel >> b) & 1);
                ++bits_in_byte;
                if (bits_in_byte == 8) {
                    result += hex::byte_to_hex(current_byte);
                    current_byte = 0;
                    bits_in_byte = 0;
                }
            }
        }
        // Pad to byte boundary at end of each row
        if (bits_in_byte > 0) {
            current_byte <<= (8 - bits_in_byte);
            result += hex::byte_to_hex(current_byte);
            current_byte = 0;
            bits_in_byte = 0;
        }
    }
    return result;
}

bool Sprite::from_hex_string(const std::string& hex_str, int width, int height) {
    auto bytes = hex::to_bytes(hex_str);
    resize(width, height);
    clear(0);

    size_t byte_idx = 0;
    int bit_idx = 7;

    for (int y = 0; y < height && byte_idx < bytes.size(); ++y) {
        for (int x = 0; x < width && byte_idx < bytes.size(); ++x) {
            uint8_t pixel = 0;
            for (int b = bpp_ - 1; b >= 0 && byte_idx < bytes.size(); --b) {
                pixel |= ((bytes[byte_idx] >> bit_idx) & 1) << b;
                --bit_idx;
                if (bit_idx < 0) {
                    bit_idx = 7;
                    ++byte_idx;
                }
            }
            set_pixel(x, y, pixel);
        }
        // Skip to next byte boundary
        if (bit_idx != 7) {
            bit_idx = 7;
            ++byte_idx;
        }
    }
    return true;
}

void Sprite::shift_left(int amount) {
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            set_pixel(x, y, (x + amount < width_) ? get_pixel(x + amount, y) : 0);
        }
    }
}

void Sprite::shift_right(int amount) {
    for (int y = 0; y < height_; ++y) {
        for (int x = width_ - 1; x >= 0; --x) {
            set_pixel(x, y, (x - amount >= 0) ? get_pixel(x - amount, y) : 0);
        }
    }
}

void Sprite::shift_up(int amount) {
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            set_pixel(x, y, (y + amount < height_) ? get_pixel(x, y + amount) : 0);
        }
    }
}

void Sprite::shift_down(int amount) {
    for (int y = height_ - 1; y >= 0; --y) {
        for (int x = 0; x < width_; ++x) {
            set_pixel(x, y, (y - amount >= 0) ? get_pixel(x, y - amount) : 0);
        }
    }
}

void Sprite::flip_horizontal() {
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_ / 2; ++x) {
            uint8_t tmp = get_pixel(x, y);
            set_pixel(x, y, get_pixel(width_ - 1 - x, y));
            set_pixel(width_ - 1 - x, y, tmp);
        }
    }
}

void Sprite::flip_vertical() {
    for (int y = 0; y < height_ / 2; ++y) {
        for (int x = 0; x < width_; ++x) {
            uint8_t tmp = get_pixel(x, y);
            set_pixel(x, y, get_pixel(x, height_ - 1 - y));
            set_pixel(x, height_ - 1 - y, tmp);
        }
    }
}

void Sprite::invert() {
    uint8_t max_val = (1 << bpp_) - 1;
    for (auto& p : pixels_) {
        p = max_val - p;
    }
}

} // namespace tokenide
