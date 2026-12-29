// Byte reader shared by the op-stream harnesses. Missing bytes read as 0.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstdio>

struct In
{
    const std::uint8_t* d;
    std::size_t n;
    std::size_t p = 0;
    In(const std::uint8_t* data, std::size_t size) : d(data), n(size) {}
    bool done() const { return p >= n; }
    std::uint8_t u8() { return p < n ? d[p++] : 0; }
    // value in [0, bound)
    std::size_t below(std::size_t bound) { return bound == 0 ? 0 : u8() % bound; }
};

// A model/container divergence is a real finding: abort so the fuzzer reports it.
#define CHECK(cond)                                                              \
    do                                                                           \
    {                                                                            \
        if (!(cond))                                                             \
        {                                                                        \
            std::fprintf(stderr, "MISMATCH %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::abort();                                                        \
        }                                                                        \
    } while (0)
