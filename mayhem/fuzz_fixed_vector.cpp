// FixedVector<int,16> op stream compared with std::vector.
#include <vector>

#include "fixed_containers/fixed_vector.hpp"
#include "fuzz_common.hpp"

using namespace fixed_containers;
static constexpr std::size_t CAP = 16;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    In in(data, size);
    FixedVector<int, CAP> fv;
    std::vector<int> mv;
    while (!in.done())
    {
        const int v = in.u8();
        switch (in.u8() % 9)
        {
        case 0: if (mv.size() < CAP) { fv.push_back(v); mv.push_back(v); } break;
        case 1: if (!mv.empty()) { fv.pop_back(); mv.pop_back(); } break;
        case 2:
        {
            std::size_t pos = in.below(mv.size() + 1);
            if (mv.size() < CAP)
            {
                fv.insert(fv.begin() + static_cast<std::ptrdiff_t>(pos), v);
                mv.insert(mv.begin() + static_cast<std::ptrdiff_t>(pos), v);
            }
            break;
        }
        case 3:
        {
            if (mv.empty()) break;
            std::size_t pos = in.below(mv.size());
            fv.erase(fv.begin() + static_cast<std::ptrdiff_t>(pos));
            mv.erase(mv.begin() + static_cast<std::ptrdiff_t>(pos));
            break;
        }
        case 4: { std::size_t n = in.below(CAP + 1); fv.resize(n, v); mv.resize(n, v); break; }
        case 5: if (mv.size() < CAP) { fv.emplace_back(v); mv.emplace_back(v); } break;
        case 6: { std::size_t n = in.below(CAP + 1); fv.assign(n, v); mv.assign(n, v); break; }
        case 7:
        {
            if (mv.size() < 2) break;
            std::size_t a = in.below(mv.size()), b = in.below(mv.size() + 1);
            if (a > b) std::swap(a, b);
            fv.erase(fv.begin() + static_cast<std::ptrdiff_t>(a), fv.begin() + static_cast<std::ptrdiff_t>(b));
            mv.erase(mv.begin() + static_cast<std::ptrdiff_t>(a), mv.begin() + static_cast<std::ptrdiff_t>(b));
            break;
        }
        case 8: fv.clear(); mv.clear(); break;
        }
        CHECK(fv.size() == mv.size());
        CHECK(std::equal(fv.begin(), fv.end(), mv.begin(), mv.end()));
        if (!mv.empty()) { CHECK(fv.front() == mv.front()); CHECK(fv.back() == mv.back()); }
    }
    return 0;
}
