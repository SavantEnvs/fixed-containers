// FixedUnorderedMap / FixedUnorderedSet (robin-hood table) vs std::unordered_*; includes erase while iterating.
#include <unordered_map>
#include <unordered_set>

#include "fixed_containers/fixed_unordered_map.hpp"
#include "fixed_containers/fixed_unordered_set.hpp"
#include "fuzz_common.hpp"

using namespace fixed_containers;
static constexpr std::size_t CAP = 16;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    In in(data, size);
    FixedUnorderedMap<int, int, CAP> fm;
    std::unordered_map<int, int> mm;
    FixedUnorderedSet<int, CAP> fs;
    std::unordered_set<int> ms;
    while (!in.done())
    {
        const int k = in.u8() % 48;
        const int v = in.u8();
        switch (in.u8() % 8)
        {
        case 0: if (mm.size() < CAP || mm.count(k)) { fm.insert_or_assign(k, v); mm.insert_or_assign(k, v); } break;
        case 1: CHECK(fm.erase(k) == mm.erase(k)); break;
        case 2: { auto a = fm.find(k); auto b = mm.find(k); CHECK((a == fm.end()) == (b == mm.end())); if (b != mm.end()) CHECK(a->second == b->second); break; }
        case 3: if (ms.size() < CAP || ms.count(k)) { fs.insert(k); ms.insert(k); } break;
        case 4: CHECK(fs.erase(k) == ms.erase(k)); break;
        case 5: CHECK(fs.contains(k) == (ms.count(k) != 0)); break;
        case 6:  // erase every entry whose key has the low bits of k, while iterating
        {
            const int mask = 3;
            for (auto it = fm.begin(); it != fm.end();)
            {
                if ((it->first & mask) == (k & mask)) it = fm.erase(it); else ++it;
            }
            std::erase_if(mm, [&](const auto& e) { return (e.first & mask) == (k & mask); });
            break;
        }
        case 7: if (mm.size() < CAP || mm.count(k)) { fm.try_emplace(k, v); mm.try_emplace(k, v); } break;
        }
        CHECK(fm.size() == mm.size());
        for (const auto& [key, val] : fm) { auto b = mm.find(key); CHECK(b != mm.end()); CHECK(b->second == val); }
        CHECK(fs.size() == ms.size());
        for (const auto& key : fs) CHECK(ms.count(key) == 1);
    }
    return 0;
}
