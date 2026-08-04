#pragma once
#include <cassert>
#include <cstdint>
#include "./vec.hpp"


struct Slicer
{
    uint32_t dimension{0};
    uint32_t slice_count{1};

    Slicer() = default;
    Slicer(uint32_t const dimension_, uint32_t const slice_count_)
        : dimension{dimension_}
    , slice_count{slice_count_}
    {}

    void setSliceCount(uint32_t const slice_count_)
    {
        assert(slice_count_ > 0);
        slice_count = slice_count_;
    }

    void setDimension(uint32_t const dimension_)
    {
        dimension = dimension_;
    }

    [[nodiscard]]
    Vec2u getSlice(uint32_t const slice_idx) const
    {
        assert(slice_idx < slice_count);
        uint64_t const d = dimension;
        uint64_t const n = slice_count;
        auto const start = static_cast<uint32_t>((d *  slice_idx     ) / n);
        auto const end   = static_cast<uint32_t>((d * (slice_idx + 1)) / n);
        return {start, end};
    }
};
