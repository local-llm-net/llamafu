// llamafu_complete_with_grammar and llamafu_complete_with_grammar_stream must
// only produce text the GBNF grammar accepts.
//
// The argument checks run everywhere. The generation checks need a GGUF model:
// set LLAMAFU_TEST_MODEL to its path. Without one the test exits with 77,
// which ctest reports as skipped. Any model works, since the grammar decides
// what can be sampled; llama.cpp's 1 MB stories260K.gguf is enough:
//   https://huggingface.co/ggml-org/models/resolve/main/tinyllamas/stories260K.gguf
#include "llamafu.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

static int failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n",           \
                         __FILE__, __LINE__, #cond);                    \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static const int kSkip = 77;

static LlamafuInferParams infer_params(const char* prompt, uint32_t seed) {
    LlamafuInferParams p;
    std::memset(&p, 0, sizeof(p));
    p.prompt = prompt;
    p.max_tokens = 16;
    p.temperature = 1.0f;  // Sample freely: only the grammar may restrict the output.
    p.top_k = 99;
    p.top_p = 0.99f;
    p.seed = seed;
    return p;
}

static std::string complete(Llamafu llamafu, const char* grammar, uint32_t seed,
                            LlamafuError* err) {
    LlamafuInferParams p = infer_params("Once upon a time", seed);
    LlamafuGrammarParams g = {grammar, "root"};
    char* out = nullptr;
    *err = llamafu_complete_with_grammar(llamafu, &p, &g, &out);
    std::string result = out ? out : "";
    std::free(out);
    return result;
}

static void collect(const char* token, void* user_data) {
    static_cast<std::string*>(user_data)->append(token);
}

static bool is_three_digits(const std::string& s) {
    return s.size() == 3 && std::isdigit(static_cast<unsigned char>(s[0])) &&
           std::isdigit(static_cast<unsigned char>(s[1])) &&
           std::isdigit(static_cast<unsigned char>(s[2]));
}

int main() {
    // Argument checks (no model needed).
    {
        LlamafuInferParams p = infer_params("x", 1);
        char* out = nullptr;
        CHECK(llamafu_complete_with_grammar(nullptr, &p, nullptr, &out) ==
              LLAMAFU_ERROR_INVALID_PARAM);
        CHECK(llamafu_complete_with_grammar_stream(nullptr, &p, nullptr, collect, nullptr) ==
              LLAMAFU_ERROR_INVALID_PARAM);
    }

    const char* model_path = std::getenv("LLAMAFU_TEST_MODEL");
    if (!model_path || !std::ifstream(model_path).good()) {
        std::printf("LLAMAFU_TEST_MODEL not set or not found; skipping generation checks\n");
        return failures ? 1 : kSkip;
    }

    LlamafuModelParams mp;
    std::memset(&mp, 0, sizeof(mp));
    mp.model_path = model_path;
    mp.n_threads = 2;
    mp.n_ctx = 256;
    Llamafu llamafu = nullptr;
    if (llamafu_init(&mp, &llamafu) != LLAMAFU_SUCCESS || !llamafu) {
        std::fprintf(stderr, "failed to load %s\n", model_path);
        return 1;
    }

    // A choice: every seed must give exactly one of the alternatives.
    for (uint32_t seed = 1; seed <= 8; ++seed) {
        LlamafuError err;
        std::string s = complete(llamafu, "root ::= \"yes\" | \"no\"", seed, &err);
        CHECK(err == LLAMAFU_SUCCESS);
        CHECK(s == "yes" || s == "no");
        std::printf("yes/no, seed %u: \"%s\"\n", seed, s.c_str());
    }

    // A fixed shape: exactly three digits, then the grammar ends generation.
    for (uint32_t seed = 1; seed <= 8; ++seed) {
        LlamafuError err;
        std::string s = complete(llamafu, "root ::= [0-9] [0-9] [0-9]", seed, &err);
        CHECK(err == LLAMAFU_SUCCESS);
        CHECK(is_three_digits(s));
        std::printf("digits, seed %u: \"%s\"\n", seed, s.c_str());
    }

    // The streaming variant applies the grammar too, starting from
    // grammar_root. (llama.cpp still requires the grammar to define "root".)
    {
        LlamafuInferParams p = infer_params("Once upon a time", 3);
        LlamafuGrammarParams g = {"root ::= \"x\"\ndigits ::= [0-9] [0-9] [0-9]", "digits"};
        std::string streamed;
        CHECK(llamafu_complete_with_grammar_stream(llamafu, &p, &g, collect, &streamed) ==
              LLAMAFU_SUCCESS);
        CHECK(is_three_digits(streamed));
        std::printf("stream, root \"digits\": \"%s\"\n", streamed.c_str());
    }

    // A grammar that doesn't parse, or lacks its root rule, is an error.
    {
        LlamafuError err;
        complete(llamafu, "root ::= (", 1, &err);
        CHECK(err == LLAMAFU_ERROR_GRAMMAR_INIT_FAILED);
        complete(llamafu, "other ::= \"a\"", 1, &err);
        CHECK(err == LLAMAFU_ERROR_GRAMMAR_INIT_FAILED);
    }

    // No grammar string means unconstrained completion, as before.
    {
        LlamafuError err;
        complete(llamafu, nullptr, 1, &err);
        CHECK(err == LLAMAFU_SUCCESS);
    }

    llamafu_free(llamafu);

    if (failures) {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("all grammar checks passed\n");
    return 0;
}
