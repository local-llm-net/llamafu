// Size helpers shared by llamafu.cpp and its tests.
#ifndef LLAMAFU_SIZES_H
#define LLAMAFU_SIZES_H

#include <cstddef>
#include <cstdint>
#include <limits>

// Number of floats needed to hold n_tokens embeddings of n_embd floats each.
// Returns false if either count is not positive or the byte size of the
// result would not fit in size_t.
inline bool llamafu_embedding_float_count(int64_t n_tokens, int64_t n_embd, size_t* out_count) {
    if (!out_count || n_tokens <= 0 || n_embd <= 0) {
        return false;
    }
    const uint64_t tokens = static_cast<uint64_t>(n_tokens);
    const uint64_t embd = static_cast<uint64_t>(n_embd);
    const uint64_t max_floats = static_cast<uint64_t>(std::numeric_limits<size_t>::max() / sizeof(float));
    if (tokens > max_floats / embd) {
        return false;
    }
    *out_count = static_cast<size_t>(tokens * embd);
    return true;
}

#endif // LLAMAFU_SIZES_H
