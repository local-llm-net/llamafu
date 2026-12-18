// Standalone checks for llamafu_sizes.h (no test framework needed, so it
// runs under ctest on every CI platform).
#include "llamafu_sizes.h"

#include <cstdio>
#include <cstdint>
#include <limits>

static int failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n",           \
                         __FILE__, __LINE__, #cond);                    \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    size_t count = 0;

    // One embedding per output token, not one in total.
    CHECK(llamafu_embedding_float_count(1, 4096, &count) && count == 4096);
    CHECK(llamafu_embedding_float_count(576, 4096, &count) && count == 576u * 4096u);
    CHECK(llamafu_embedding_float_count(729, 1152, &count) && count == 729u * 1152u);

    // Non-positive counts are rejected and leave the output alone.
    count = 7;
    CHECK(!llamafu_embedding_float_count(0, 4096, &count));
    CHECK(!llamafu_embedding_float_count(576, 0, &count));
    CHECK(!llamafu_embedding_float_count(-1, 4096, &count));
    CHECK(!llamafu_embedding_float_count(576, -4096, &count));
    CHECK(count == 7);
    CHECK(!llamafu_embedding_float_count(1, 1, nullptr));

    // Byte sizes that don't fit in size_t are rejected.
    const int64_t max_floats = static_cast<int64_t>(
        std::numeric_limits<size_t>::max() / sizeof(float) > static_cast<size_t>(INT64_MAX)
            ? INT64_MAX
            : std::numeric_limits<size_t>::max() / sizeof(float));
    CHECK(llamafu_embedding_float_count(max_floats, 1, &count));
    CHECK(!llamafu_embedding_float_count(INT64_MAX, INT64_MAX, &count));
    CHECK(!llamafu_embedding_float_count(INT32_MAX, INT64_MAX / 2, &count));

    if (failures == 0) {
        std::printf("test_sizes: all checks passed\n");
        return 0;
    }
    return 1;
}
