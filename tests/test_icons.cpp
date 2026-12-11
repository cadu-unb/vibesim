// Headless icon tests: every component type has an icon, it stays on the icon grid and
// no two types share the same drawing.
import std;
import vs.model;
import vs.icons;

using namespace vs;

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...)                                                                       \
    do {                                                                                       \
        if (cond) ++g_pass;                                                                    \
        else { ++g_fail; std::println("  FAIL {}:{}: {} {}", __FILE__, __LINE__, #cond, std::format(__VA_ARGS__)); } \
    } while (0)

static void test_coverage_and_bounds() {
    for (std::size_t t = 0; t < std::size_t(CompType::Count); ++t) {
        const auto icon = icon_of(CompType(t));
        CHECK(!icon.empty(), "{} has no icon", kTypes[t].name);
        for (std::size_t i = 0; i < icon.size(); ++i) {
            const IconExtent e = icon_extent(icon[i]);
            CHECK(e.x0 >= 0 && e.y0 >= 0 && e.x1 <= kIconGrid && e.y1 <= kIconGrid, "{} primitive {} spans ({}, {}) - ({}, {})",
                  kTypes[t].name, i, e.x0, e.y0, e.x1, e.y1);
        }
    }
}

static void test_unique() {
    for (std::size_t a = 0; a < std::size_t(CompType::Count); ++a) {
        for (std::size_t b = a + 1; b < std::size_t(CompType::Count); ++b)
            CHECK(!std::ranges::equal(icon_of(CompType(a)), icon_of(CompType(b))), "{} and {} have the same icon", kTypes[a].name,
                  kTypes[b].name);
    }
}

int main() {
    struct T { const char* name; void (*fn)(); };
    T tests[] = {{"icons: coverage + grid bounds", test_coverage_and_bounds}, {"icons: unique per type", test_unique}};
    for (auto& t : tests) {
        int before = g_fail;
        t.fn();
        std::println("{} {}", g_fail == before ? "ok  " : "FAIL", t.name);
    }
    std::println("\n{} checks passed, {} failed", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
