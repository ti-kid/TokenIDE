#pragma once
#include "real_data.h"
#include "var8x.h"
#include <vector>

namespace tokenide {

/// TI real number list variable (.8xl)
class RealList8x : public Var8x {
public:
    RealList8x();

    /// Get/set list elements
    const std::vector<RealData>& elements() const { return elements_; }
    void set_elements(const std::vector<RealData>& elems);

    /// Add an element
    void add(const RealData& val);
    void add(double val);

    /// Get element count
    size_t count() const { return elements_.size(); }

    /// Access by index
    const RealData& operator[](size_t i) const { return elements_[i]; }
    RealData& operator[](size_t i) { return elements_[i]; }

protected:
    bool on_read(const uint8_t* var_data, size_t var_len) override;
    std::vector<uint8_t> on_write() const override;

private:
    std::vector<RealData> elements_;
};

} // namespace tokenide
