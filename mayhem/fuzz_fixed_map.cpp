// FixedMap / FixedSet (red-black tree) op stream compared with std::map / std::set.
#include <map>
#include <set>

#include "fixed_containers/fixed_map.hpp"
#include "fixed_containers/fixed_set.hpp"
#include "fuzz_common.hpp"

using namespace fixed_containers;
static constexpr std::size_t CAP = 16;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    In in(data, size);
    FixedMap<int, int, CAP> fm;
    std::map<int, int> mm;
    FixedSet<int, CAP> fs;
    std::set<int> ms;
    while (!in.done())
    {
        const int k = in.u8() % 40;
        const int v = in.u8();
        switch (in.u8() % 8)
        {
        case 0: if (mm.size() < CAP || mm.count(k)) { fm.insert_or_assign(k, v); mm.insert_or_assign(k, v); } break;
        case 1: CHECK(fm.erase(k) == mm.erase(k)); break;
        case 2: { auto a = fm.find(k); auto b = mm.find(k); CHECK((a == fm.end()) == (b == mm.end())); if (b != mm.end()) CHECK(a->second == b->second); break; }
        case 3: { auto a = fm.lower_bound(k); auto b = mm.lower_bound(k); CHECK((a == fm.end()) == (b == mm.end())); if (b != mm.end()) CHECK(a->first == b->first); break; }
        case 4: if (ms.size() < CAP || ms.count(k)) { fs.insert(k); ms.insert(k); } break;
        case 5: CHECK(fs.erase(k) == ms.erase(k)); break;
        case 6: { auto a = fs.upper_bound(k); auto b = ms.upper_bound(k); CHECK((a == fs.end()) == (b == ms.end())); if (b != ms.end()) CHECK(*a == *b); break; }
        case 7: if (mm.size() < CAP || mm.count(k)) { fm.try_emplace(k, v); mm.try_emplace(k, v); } break;
        }
        CHECK(fm.size() == mm.size());
        CHECK(std::equal(fm.begin(), fm.end(), mm.begin(), mm.end(),
                         [](const auto& a, const auto& b) { return a.first == b.first && a.second == b.second; }));
        CHECK(fs.size() == ms.size());
        CHECK(std::equal(fs.begin(), fs.end(), ms.begin(), ms.end()));
    }
    return 0;
}
