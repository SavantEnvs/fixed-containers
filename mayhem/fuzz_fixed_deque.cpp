// FixedDeque / FixedCircularDeque / FixedList op streams compared with std::deque / std::list.
#include <deque>
#include <list>

#include "fixed_containers/fixed_circular_deque.hpp"
#include "fixed_containers/fixed_deque.hpp"
#include "fixed_containers/fixed_list.hpp"
#include "fixed_containers/fixed_queue.hpp"
#include "fixed_containers/fixed_stack.hpp"
#include "fuzz_common.hpp"

using namespace fixed_containers;
static constexpr std::size_t CAP = 16;

template <class F, class M>
static void same(const F& f, const M& m)
{
    CHECK(f.size() == m.size());
    CHECK(std::equal(f.begin(), f.end(), m.begin(), m.end()));
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    In in(data, size);
    FixedDeque<int, CAP> fd;
    std::deque<int> md;
    FixedCircularDeque<int, CAP> fc;
    std::deque<int> mc;
    FixedList<int, CAP> fl;
    std::list<int> ml;
    FixedQueue<int, CAP> fq;
    std::deque<int> mq;
    FixedStack<int, CAP> fk;
    std::deque<int> mk;
    while (!in.done())
    {
        const int v = in.u8();
        switch (in.u8() % 12)
        {
        case 0: if (md.size() < CAP) { fd.push_back(v); md.push_back(v); } break;
        case 1: if (md.size() < CAP) { fd.push_front(v); md.push_front(v); } break;
        case 2: if (!md.empty()) { fd.pop_back(); md.pop_back(); } break;
        case 3: if (!md.empty()) { fd.pop_front(); md.pop_front(); } break;
        case 4:
        {
            std::size_t pos = in.below(md.size() + 1);
            if (md.size() < CAP) { fd.insert(fd.begin() + static_cast<std::ptrdiff_t>(pos), v); md.insert(md.begin() + static_cast<std::ptrdiff_t>(pos), v); }
            break;
        }
        case 5:
        {
            if (md.empty()) break;
            std::size_t pos = in.below(md.size());
            fd.erase(fd.begin() + static_cast<std::ptrdiff_t>(pos)); md.erase(md.begin() + static_cast<std::ptrdiff_t>(pos));
            break;
        }
        case 6:
            if (in.u8() & 1) { if (mc.size() < CAP) { fc.push_back(v); mc.push_back(v); } }
            else { if (mc.size() < CAP) { fc.push_front(v); mc.push_front(v); } }
            break;
        case 7:
            if (!mc.empty()) { if (in.u8() & 1) { fc.pop_front(); mc.pop_front(); } else { fc.pop_back(); mc.pop_back(); } }
            break;
        case 8:
        {
            std::size_t pos = in.below(ml.size() + 1);
            if (ml.size() < CAP) { auto it = ml.begin(); std::advance(it, pos); ml.insert(it, v); fl.insert(std::next(fl.begin(), static_cast<std::ptrdiff_t>(pos)), v); }
            break;
        }
        case 9:
        {
            if (ml.empty()) break;
            std::size_t pos = in.below(ml.size());
            auto it = ml.begin(); std::advance(it, pos); ml.erase(it);
            fl.erase(std::next(fl.begin(), static_cast<std::ptrdiff_t>(pos)));
            break;
        }
        case 10:
            if (in.u8() & 1) { if (mq.size() < CAP) { fq.push(v); mq.push_back(v); } }
            else if (!mq.empty()) { CHECK(fq.front() == mq.front()); fq.pop(); mq.pop_front(); }
            break;
        case 11:
            if (in.u8() & 1) { if (mk.size() < CAP) { fk.push(v); mk.push_back(v); } }
            else if (!mk.empty()) { CHECK(fk.top() == mk.back()); fk.pop(); mk.pop_back(); }
            break;
        }
        same(fd, md);
        same(fc, mc);
        CHECK(fl.size() == ml.size());
        CHECK(std::equal(fl.begin(), fl.end(), ml.begin(), ml.end()));
        CHECK(fq.size() == mq.size());
        CHECK(fk.size() == mk.size());
    }
    return 0;
}
