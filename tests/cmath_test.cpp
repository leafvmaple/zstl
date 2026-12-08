#include <sys/cmath.hpp>
#include <sys/type_traits.hpp>
#include <cassert>
#include <limits>

static_assert(sys::is_same_v<decltype(sys::round(0.0f)), float>);
static_assert(sys::is_same_v<decltype(sys::round(0.0)), double>);
static_assert(sys::is_same_v<decltype(sys::lround(0.0f)), long>);
static_assert(sys::is_same_v<decltype(sys::lround(0.0)), long>);
static_assert(sys::is_same_v<decltype(sys::llround(0.0f)), long long>);
static_assert(sys::is_same_v<decltype(sys::llround(0.0)), long long>);

int main() {
    // Basic rounding & halfway away from zero.
    assert(sys::round(0.0f) == 0.0f);
    assert(sys::round(0.4f) == 0.0f);
    assert(sys::round(0.5f) == 1.0f);
    assert(sys::round(2.5f) == 3.0f);
    assert(sys::round(-0.4f) == 0.0f);
    assert(sys::round(-0.5f) == -1.0f);
    assert(sys::round(-2.5f) == -3.0f);

    assert(sys::round(0.0) == 0.0);
    assert(sys::round(0.5) == 1.0);
    assert(sys::round(-0.5) == -1.0);
    assert(sys::round(-2.5) == -3.0);

    // IEEE-754 edge cases: largest float < 0.5f and odd integer >= 2^23.
    assert(sys::round(0.49999997f) == 0.0f);
    assert(sys::round(-0.49999997f) == 0.0f);
    assert(sys::round(8388609.0f) == 8388609.0f);
    assert(sys::round(-8388609.0f) == -8388609.0f);

    // Infinity and NaN passthrough.
    const float infF = std::numeric_limits<float>::infinity();
    assert(sys::round(infF) == infF);
    assert(sys::round(-infF) == -infF);
    const float nanF = std::numeric_limits<float>::quiet_NaN();
    assert(sys::round(nanF) != sys::round(nanF));

    // lround / llround.
    assert(sys::lround(0.0f) == 0L);
    assert(sys::lround(0.5f) == 1L);
    assert(sys::lround(-0.5f) == -1L);
    assert(sys::lround(-2.5) == -3L);
    assert(sys::lround(0.49999997f) == 0L);
    assert(sys::llround(1000000000.5) == 1000000001LL);
    assert(sys::llround(-1000000000.5) == -1000000001LL);
}
