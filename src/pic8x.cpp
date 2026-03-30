#include "tokenide/pic8x.h"
#include <algorithm>
#include <cstring>

namespace tokenide {

// --- Pic8x (B&W 96x64, 1bpp) ---

Pic8x::Pic8x() : Var8x(CalcType::TI83Plus, VarType::Picture) {
    clear();
}

bool Pic8x::get_pixel(int x, int y) const {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return false;
    int byte_idx = y * (WIDTH / 8) + x / 8;
    int bit_idx = 7 - (x % 8); // MSB first
    if (byte_idx >= static_cast<int>(data_.size())) return false;
    return (data_[byte_idx] >> bit_idx) & 1;
}

void Pic8x::set_pixel(int x, int y, bool on) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    int byte_idx = y * (WIDTH / 8) + x / 8;
    int bit_idx = 7 - (x % 8);
    if (byte_idx >= static_cast<int>(data_.size())) return;
    if (on)
        data_[byte_idx] |= (1 << bit_idx);
    else
        data_[byte_idx] &= ~(1 << bit_idx);
}

void Pic8x::clear() {
    data_.assign(DATA_SIZE, 0);
}

bool Pic8x::on_read(const uint8_t* var_data, size_t var_len) {
    if (var_len < static_cast<size_t>(DATA_SIZE)) return false;
    data_.assign(var_data, var_data + DATA_SIZE);
    return true;
}

// --- Pic8xC (Color 265x165, 4bpp) ---

Pic8xC::Pic8xC() : Var8x(CalcType::TI83Plus, VarType::Picture) {
    clear();
}

uint8_t Pic8xC::get_pixel(int x, int y) const {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return 0;
    int idx = y * WIDTH + x;
    int byte_idx = idx / 2;
    if (byte_idx >= static_cast<int>(pixels_.size())) return 0;
    if (idx % 2 == 0)
        return (pixels_[byte_idx] >> 4) & 0x0F;
    else
        return pixels_[byte_idx] & 0x0F;
}

void Pic8xC::set_pixel(int x, int y, uint8_t color_index) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    color_index &= 0x0F;
    int idx = y * WIDTH + x;
    int byte_idx = idx / 2;
    if (byte_idx >= static_cast<int>(pixels_.size())) return;
    if (idx % 2 == 0)
        pixels_[byte_idx] = (pixels_[byte_idx] & 0x0F) | (color_index << 4);
    else
        pixels_[byte_idx] = (pixels_[byte_idx] & 0xF0) | color_index;
}

void Pic8xC::clear() {
    int total_pixels = WIDTH * HEIGHT;
    pixels_.assign((total_pixels + 1) / 2, 0);
    palette_.assign(16, 0);
}

bool Pic8xC::on_read(const uint8_t* var_data, size_t var_len) {
    // First 32 bytes: 16 RGB565 palette entries
    if (var_len < 32) return false;
    palette_.resize(16);
    for (int i = 0; i < 16; ++i) {
        palette_[i] = var_data[i * 2] | (var_data[i * 2 + 1] << 8);
    }
    // Remaining: 4bpp pixel data
    size_t pixel_data_len = var_len - 32;
    pixels_.assign(var_data + 32, var_data + 32 + pixel_data_len);
    return true;
}

std::vector<uint8_t> Pic8xC::on_write() const {
    std::vector<uint8_t> result;
    // Palette
    for (auto c : palette_) {
        result.push_back(c & 0xFF);
        result.push_back((c >> 8) & 0xFF);
    }
    // Pixel data
    result.insert(result.end(), pixels_.begin(), pixels_.end());
    return result;
}

// --- Image8xC (Color 133x83, RGB565) ---

Image8xC::Image8xC() : Var8x(CalcType::TI83Plus, VarType::Image) {
    clear();
}

uint16_t Image8xC::get_pixel(int x, int y) const {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return 0;
    return pixels_[y * WIDTH + x];
}

void Image8xC::set_pixel(int x, int y, uint16_t rgb565) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    pixels_[y * WIDTH + x] = rgb565;
}

void Image8xC::clear() {
    pixels_.assign(WIDTH * HEIGHT, 0xFFFF); // white
}

void Image8xC::rgb565_to_rgb(uint16_t c, uint8_t& r, uint8_t& g, uint8_t& b) {
    r = ((c >> 11) & 0x1F) * 255 / 31;
    g = ((c >> 5) & 0x3F) * 255 / 63;
    b = (c & 0x1F) * 255 / 31;
}

uint16_t Image8xC::rgb_to_rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

bool Image8xC::on_read(const uint8_t* var_data, size_t var_len) {
    size_t expected = WIDTH * HEIGHT * 2;
    if (var_len < expected) return false;
    pixels_.resize(WIDTH * HEIGHT);
    for (int i = 0; i < WIDTH * HEIGHT; ++i) {
        pixels_[i] = var_data[i * 2] | (var_data[i * 2 + 1] << 8);
    }
    return true;
}

std::vector<uint8_t> Image8xC::on_write() const {
    std::vector<uint8_t> result;
    result.reserve(pixels_.size() * 2);
    for (auto c : pixels_) {
        result.push_back(c & 0xFF);
        result.push_back((c >> 8) & 0xFF);
    }
    return result;
}

} // namespace tokenide
