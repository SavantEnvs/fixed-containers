// FixedString<32> op stream compared with a std::string model (substr, append, insert, erase, ...).
#include <string>
#include <string_view>

#include "fixed_containers/fixed_string.hpp"
#include "fuzz_common.hpp"

using namespace fixed_containers;
static constexpr std::size_t CAP = 32;

static std::string chunk(In& in)
{
    std::string s;
    const std::size_t n = in.below(12);
    for (std::size_t i = 0; i < n; ++i) s.push_back(static_cast<char>('a' + in.below(4)));
    return s;
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    In in(data, size);
    FixedString<CAP> fs;
    std::string ms;
    while (!in.done())
    {
        switch (in.u8() % 11)
        {
        case 0:  // append (capacity-guarded: length_error aborts by contract)
        {
            auto c = chunk(in);
            if (ms.size() + c.size() > CAP) break;
            fs.append(c); ms.append(c);
            break;
        }
        case 1:
        {
            if (ms.size() >= CAP) break;
            char c = static_cast<char>('a' + in.below(4));
            fs.push_back(c); ms.push_back(c);
            break;
        }
        case 2: if (!ms.empty()) { fs.pop_back(); ms.pop_back(); } break;
        case 3:  // insert at pos <= size
        {
            auto c = chunk(in);
            std::size_t pos = in.below(ms.size() + 1);
            if (ms.size() + c.size() > CAP) break;
            fs.insert(fs.begin() + static_cast<std::ptrdiff_t>(pos), std::string_view(c)); ms.insert(pos, c);
            break;
        }
        case 4:  // erase(pos, count)
        {
            std::size_t pos = in.below(ms.size() + 1);
            std::size_t cnt = in.below(ms.size() + 2);
            if (pos < ms.size()) { fs.erase(pos, cnt); ms.erase(pos, cnt); }
            break;
        }
        case 5:  // substr with any pos <= size, including pos == size() (mined fix 6d70e18679)
        {
            std::size_t pos = in.below(ms.size() + 1);
            std::size_t len = in.below(ms.size() + 3);
            CHECK(fs.substr(pos, len) == std::string_view(ms).substr(pos, len));
            CHECK(fs.substr(ms.size()).empty());
            break;
        }
        case 6:
        {
            auto c = chunk(in);
            CHECK(fs.find(std::string_view(c)) == ms.find(c));
            CHECK(fs.rfind(std::string_view(c)) == ms.rfind(c));
            break;
        }
        case 7:
        {
            auto c = chunk(in);
            CHECK((fs.compare(std::string_view(c)) < 0) == (ms.compare(c) < 0));
            CHECK((fs.compare(std::string_view(c)) == 0) == (ms.compare(c) == 0));
            break;
        }
        case 8:
        {
            auto c = chunk(in);
            if (c.size() > CAP) break;
            fs.assign(std::string_view(c)); ms.assign(c);
            break;
        }
        case 9:
        {
            std::size_t n = in.below(CAP + 1);
            fs.resize(n, 'z'); ms.resize(n, 'z');
            break;
        }
        case 10: fs.clear(); ms.clear(); break;
        }
        CHECK(std::string_view(fs) == std::string_view(ms));
        CHECK(fs.size() == ms.size());
        CHECK(fs.c_str()[fs.size()] == '\0');
    }
    return 0;
}
