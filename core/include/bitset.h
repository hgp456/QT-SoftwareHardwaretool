#ifndef EMBEDDED_TOOL_BITSET_H
#define EMBEDDED_TOOL_BITSET_H

#include <cstddef>
#include <vector>

/**
 * Minimal bit set used by the genetic algorithm.
 *
 * The project only needs a handful of boost::dynamic_bitset operations.
 * Keeping this tiny implementation in-tree removes the Boost dependency and
 * lets the application build with nothing but a C++17 compiler and Qt.
 */
class Bitset
{
public:
    using reference = std::vector<bool>::reference;
    using const_reference = std::vector<bool>::const_reference;

    Bitset() = default;
    explicit Bitset(std::size_t size, unsigned long value = 0) { assign(size, value); }

    void assign(std::size_t size, unsigned long value = 0)
    {
        bits_.assign(size, false);
        const std::size_t width = sizeof(unsigned long) * 8;
        for (std::size_t i = 0; i < size && i < width; ++i)
            bits_[i] = ((value >> i) & 1UL) != 0;
    }

    void resize(std::size_t size, bool value = false) { bits_.resize(size, value); }
    void flip(std::size_t index) { bits_[index] = !bits_[index]; }

    std::size_t size() const { return bits_.size(); }
    bool empty() const { return bits_.empty(); }

    std::size_t count() const
    {
        std::size_t result = 0;
        for (bool bit : bits_)
            result += bit ? 1 : 0;
        return result;
    }

    reference operator[](std::size_t index) { return bits_[index]; }
    const_reference operator[](std::size_t index) const { return bits_[index]; }

private:
    std::vector<bool> bits_;
};

#endif // EMBEDDED_TOOL_BITSET_H
