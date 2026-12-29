// FixedBitset<70>: string constructor (pos/count/chars), to_string, bit ops, vs std::bitset<70>.
#include <bitset>
#include <string>
#include <string_view>

#include "fixed_containers/fixed_bitset.hpp"
#include "fuzz_common.hpp"

using namespace fixed_containers;
static constexpr std::size_t N = 70;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    In in(data, size);
    // Input layout: [len][pos][count][chars...][op stream...]
    const std::size_t len = in.below(100);
    std::string s;
    for (std::size_t i = 0; i < len; ++i) s.push_back((in.u8() & 1) ? '1' : '0');
    // Contract (same as std::bitset): pos <= str.size().
    const std::size_t pos = in.below(len + 1);
    const std::size_t count = (in.u8() & 1) ? std::string::npos : in.below(len + 2);

    FixedBitset<N> fb(s, pos, count);
    std::bitset<N> sb(s, pos, count);
    CHECK(fb.to_string() == sb.to_string());
    CHECK(fb.count() == sb.count());

    // const char* and string_view-less pointer constructor.
    const std::string tail = s.substr(pos);
    FixedBitset<N> fb2(tail.c_str());
    std::bitset<N> sb2(tail.c_str());
    CHECK(fb2.to_string() == sb2.to_string());

    std::bitset<N> other(0x5555555555555555ULL);
    FixedBitset<N> fother(0x5555555555555555ULL);
    while (!in.done())
    {
        const std::size_t p = in.below(N);
        const bool bv = (in.u8() & 1) != 0;
        switch (in.u8() % 9)
        {
        case 0: fb.set(p, bv); sb.set(p, bv); break;
        case 1: fb.reset(p); sb.reset(p); break;
        case 2: fb.flip(p); sb.flip(p); break;
        case 3: CHECK(fb.test(p) == sb.test(p)); break;
        case 4: fb &= fother; sb &= other; break;
        case 5: fb |= fother; sb |= other; break;
        case 6: fb ^= fother; sb ^= other; break;
        case 7: fb.flip(); sb.flip(); break;
        case 8: CHECK(fb.any() == sb.any()); CHECK(fb.none() == sb.none()); CHECK(fb.all() == sb.all()); break;
        }
        CHECK(fb.to_string() == sb.to_string());
        CHECK(fb.count() == sb.count());
    }
    return 0;
}
