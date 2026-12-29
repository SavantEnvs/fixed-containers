// Raw views (FixedMapRawView, FixedUnorderedMapRawView, FixedDequeRawView) read a container's
// memory as bytes. The input drives an op stream on real containers (so the memory is a valid
// container layout, which is the views' precondition: they are built from a live container's
// address, sizes, alignments and max_size, as the library's own tests do); after every op the
// view is walked and must agree with the container.
#include <cstddef>
#include <cstring>

#include "fixed_containers/fixed_deque.hpp"
#include "fixed_containers/fixed_deque_raw_view.hpp"
#include "fixed_containers/fixed_map.hpp"
#include "fixed_containers/fixed_map_raw_view.hpp"
#include "fixed_containers/fixed_red_black_tree_nodes.hpp"
#include "fixed_containers/fixed_red_black_tree_types.hpp"
#include "fixed_containers/fixed_unordered_map.hpp"
#include "fixed_containers/fixed_unordered_map_raw_view.hpp"
#include "fuzz_common.hpp"

using namespace fixed_containers;
static constexpr std::size_t CAP = 12;

template <typename T>
static T rd(const std::byte* p)
{
    T v;
    std::memcpy(&v, p, sizeof(T));
    return v;
}

template <typename M>
static void check_map(const M& m)
{
    const FixedMapRawView v(
        &m, sizeof(int), alignof(int), sizeof(std::int16_t), alignof(std::int16_t), m.max_size(),
        fixed_red_black_tree_detail::RedBlackTreeNodeColorCompactness::EMBEDDED_COLOR,
        fixed_red_black_tree_detail::RedBlackTreeStorageType::FIXED_INDEX_POOL);
    CHECK(v.size() == m.size());
    auto mi = m.begin();
    auto vi = v.begin();
    for (; mi != m.end(); ++mi, ++vi)
    {
        CHECK(vi != v.end());
        CHECK(rd<int>(vi->key()) == mi->first);
        CHECK(rd<std::int16_t>(vi->value()) == mi->second);
    }
    CHECK(vi == v.end());
}

template <typename M>
static void check_umap(const M& m)
{
    const FixedUnorderedMapRawView v(
        &m, sizeof(int), alignof(int), sizeof(std::int16_t), alignof(std::int16_t), m.max_size());
    CHECK(v.size() == m.size());
    auto mi = m.begin();
    auto vi = v.begin();
    for (; mi != m.end(); ++mi, ++vi)
    {
        CHECK(vi != v.end());
        CHECK(rd<int>((*vi).key()) == mi->first);
        CHECK(rd<std::int16_t>((*vi).value()) == mi->second);
    }
    CHECK(vi == v.end());
}

template <typename D>
static void check_deque(const D& d)
{
    const FixedDequeRawView<> v(&d, sizeof(std::int32_t), alignof(std::int32_t), d.max_size());
    CHECK(v.size() == d.size());
    auto di = d.begin();
    auto vi = v.begin();
    for (; di != d.end(); ++di, ++vi)
    {
        CHECK(vi != v.end());
        CHECK(rd<std::int32_t>(*vi) == *di);
    }
    CHECK(vi == v.end());
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    In in(data, size);
    FixedMap<int, std::int16_t, CAP> fm;
    FixedUnorderedMap<int, std::int16_t, CAP> um;
    FixedDeque<std::int32_t, CAP> dq;
    while (!in.done())
    {
        const int k = in.u8() % 24;
        const auto v = static_cast<std::int16_t>(in.u8() * 257);
        switch (in.u8() % 9)
        {
        case 0: if (fm.size() < CAP || fm.contains(k)) fm.insert_or_assign(k, v); break;
        case 1: fm.erase(k); break;
        case 2: if (um.size() < CAP || um.contains(k)) um.insert_or_assign(k, v); break;
        case 3: um.erase(k); break;
        case 4: if (dq.size() < CAP) dq.push_back(k * 1000 + v); break;
        case 5: if (dq.size() < CAP) dq.push_front(k * 1000 + v); break;
        case 6: if (!dq.empty()) dq.pop_front(); break;
        case 7: if (!dq.empty()) dq.pop_back(); break;
        case 8: fm.clear(); um.clear(); dq.clear(); break;
        }
        check_map(fm);
        check_umap(um);
        check_deque(dq);
    }
    return 0;
}
