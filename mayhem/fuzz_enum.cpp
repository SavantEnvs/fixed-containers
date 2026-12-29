// EnumSet / EnumMap / EnumArray op streams compared with std::set / std::map.
#include <map>
#include <set>

#include "fixed_containers/enum_array.hpp"
#include "fixed_containers/enum_map.hpp"
#include "fixed_containers/enum_set.hpp"
#include "fuzz_common.hpp"

using namespace fixed_containers;

enum class Color : int
{
    RED, ORANGE, YELLOW, GREEN, BLUE, INDIGO, VIOLET, BLACK, WHITE, GREY
};
static constexpr int NCOL = 10;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    In in(data, size);
    EnumSet<Color> es;
    std::set<Color> ms;
    EnumMap<Color, int> em;
    std::map<Color, int> mm;
    EnumArray<Color, int> ea{};
    int ma[NCOL] = {};
    while (!in.done())
    {
        const auto c = static_cast<Color>(in.below(NCOL));
        const int v = in.u8();
        switch (in.u8() % 8)
        {
        case 0: es.insert(c); ms.insert(c); break;
        case 1: CHECK(es.erase(c) == ms.erase(c)); break;
        case 2: CHECK(es.contains(c) == (ms.count(c) != 0)); break;
        case 3: em.insert_or_assign(c, v); mm.insert_or_assign(c, v); break;
        case 4: CHECK(em.erase(c) == mm.erase(c)); break;
        case 5: { auto a = em.find(c); auto b = mm.find(c); CHECK((a == em.end()) == (b == mm.end())); if (b != mm.end()) CHECK(a->second == b->second); break; }
        case 6: ea.at(c) = v; ma[static_cast<int>(c)] = v; break;
        case 7: es.clear(); ms.clear(); em.clear(); mm.clear(); break;
        }
        CHECK(es.size() == ms.size());
        CHECK(std::equal(es.begin(), es.end(), ms.begin(), ms.end()));
        CHECK(em.size() == mm.size());
        CHECK(std::equal(em.begin(), em.end(), mm.begin(), mm.end(),
                         [](const auto& a, const auto& b) { return a.first == b.first && a.second == b.second; }));
        for (int i = 0; i < NCOL; ++i) CHECK(ea.at(static_cast<Color>(i)) == ma[i]);
    }
    return 0;
}
