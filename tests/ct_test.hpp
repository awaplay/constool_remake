// Minimal self-registering unit test framework for constool (no external dependencies).
//   CT_TEST(name) { CT_CHECK(cond); CT_CHECK_EQ(a, b); }
#pragma once

#include <cstdio>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace cttest {
struct Case { const char* name; std::function<void()> fn; };
inline std::vector<Case>& registry() { static std::vector<Case> r; return r; }
inline int& failures() { static int f = 0; return f; }
struct Registrar { Registrar(const char* n, std::function<void()> f) { registry().push_back({n, std::move(f)}); } };
template <class T> std::string show(const T& v) {
    if constexpr (requires(std::ostream& o, const T& x) { o << x; }) { std::ostringstream s; s << v; return s.str(); }
    else return "<?>";
}
inline void fail(const char* file, int line, const std::string& msg) {
    ++failures();
    std::printf("  FAILED %s:%d: %s\n", file, line, msg.c_str());
}
}  // namespace cttest

#define CT_CAT2(a, b) a##b
#define CT_CAT(a, b) CT_CAT2(a, b)
#define CT_TEST(name)                                                                   \
    static void CT_CAT(ct_test_fn_, name)();                                            \
    static ::cttest::Registrar CT_CAT(ct_test_reg_, name)(#name, &CT_CAT(ct_test_fn_, name)); \
    static void CT_CAT(ct_test_fn_, name)()
#define CT_CHECK(cond) \
    do { if (!(cond)) ::cttest::fail(__FILE__, __LINE__, "CHECK(" #cond ")"); } while (0)
#define CT_CHECK_EQ(a, b)                                                                       \
    do { auto&& ct_a_ = (a); auto&& ct_b_ = (b);                                                \
         if (!(ct_a_ == ct_b_)) ::cttest::fail(__FILE__, __LINE__, std::string("CHECK_EQ(" #a ", " #b "): ") + \
             ::cttest::show(ct_a_) + " vs " + ::cttest::show(ct_b_)); } while (0)
