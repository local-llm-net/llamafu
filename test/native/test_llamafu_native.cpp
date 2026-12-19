// GoogleTest suite for the llamafu C API (android/src/main/cpp/llamafu.h).
//
// None of these tests need a model file: they cover argument validation,
// the model-load failure path, and the pure helpers (format detection,
// JSON/grammar utilities, sampler construction, free functions).
//
// Built by the root CMakeLists.txt when GoogleTest is installed, and run by
// ctest in the "C++ Tests" CI job.

#include <gtest/gtest.h>

#include "llamafu.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

namespace {

class LlamafuNativeTest : public ::testing::Test {
protected:
    void TearDown() override {
        if (llamafu) {
            llamafu_free(llamafu);
            llamafu = nullptr;
        }
    }

    static LlamafuModelParams defaultModelParams(const char* path) {
        LlamafuModelParams params = {};
        params.model_path = path;
        params.mmproj_path = nullptr;
        params.n_ctx = 512;
        params.n_threads = 1;
        params.use_gpu = 0;
        return params;
    }

    Llamafu llamafu = nullptr;
};

TEST_F(LlamafuNativeTest, InitRejectsMissingArguments) {
    LlamafuModelParams params = defaultModelParams("model.gguf");
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_init(nullptr, &llamafu));
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_init(&params, nullptr));
    EXPECT_EQ(nullptr, llamafu);
}

TEST_F(LlamafuNativeTest, InitRejectsBadModelPath) {
    LlamafuModelParams params = defaultModelParams(nullptr);
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_init(&params, &llamafu));

    params.model_path = "";
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_init(&params, &llamafu));

    const std::string long_path(9000, 'a');
    params.model_path = long_path.c_str();
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_init(&params, &llamafu));
    EXPECT_EQ(nullptr, llamafu);
}

TEST_F(LlamafuNativeTest, InitFailsCleanlyOnMissingModelFile) {
    LlamafuModelParams params = defaultModelParams("does-not-exist.gguf");
    EXPECT_EQ(LLAMAFU_ERROR_MODEL_LOAD_FAILED, llamafu_init(&params, &llamafu));
    EXPECT_EQ(nullptr, llamafu);
}

TEST_F(LlamafuNativeTest, InitFailsCleanlyOnCorruptModelFile) {
    const char* path = "llamafu_test_not_a_model.gguf";
    {
        std::ofstream file(path, std::ios::binary);
        file << "this is not a GGUF file";
    }
    LlamafuModelParams params = defaultModelParams(path);
    EXPECT_EQ(LLAMAFU_ERROR_MODEL_LOAD_FAILED, llamafu_init(&params, &llamafu));
    EXPECT_EQ(nullptr, llamafu);
    std::remove(path);
}

TEST_F(LlamafuNativeTest, TokenizeAndDetokenizeRejectNullHandle) {
    LlamafuToken* tokens = nullptr;
    int32_t n_tokens = 0;
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM,
              llamafu_tokenize(nullptr, "test", 4, &tokens, &n_tokens, true, false));
    EXPECT_EQ(nullptr, tokens);

    char* text = nullptr;
    const LlamafuToken ids[] = {1, 2, 3};
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM,
              llamafu_detokenize(nullptr, ids, 3, &text, false, false));
    EXPECT_EQ(nullptr, text);
}

TEST_F(LlamafuNativeTest, CompleteRejectsNullArguments) {
    LlamafuInferParams params = {};
    params.prompt = "hello";
    params.max_tokens = 16;
    params.temperature = 0.7f;
    char* result = nullptr;

    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_complete(nullptr, &params, &result));
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_complete_stream(nullptr, &params, nullptr, nullptr));
    EXPECT_EQ(nullptr, result);
}

TEST_F(LlamafuNativeTest, MultimodalAndEmbeddingsRejectNullHandle) {
    LlamafuMultimodalInferParams mm = {};
    char* result = nullptr;
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_multimodal_complete(nullptr, &mm, &result));

    float* embeddings = nullptr;
    int32_t n_embd = 0;
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM,
              llamafu_get_embeddings(nullptr, "text", &embeddings, &n_embd));
    EXPECT_EQ(nullptr, embeddings);

    LlamafuModelInfo info;
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_get_model_info(nullptr, &info));
}

TEST_F(LlamafuNativeTest, LoraCallsRejectNullHandle) {
    LlamafuLoraAdapter adapter = nullptr;
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM,
              llamafu_load_lora_adapter_from_file(nullptr, "adapter.gguf", 1.0f, &adapter));
    EXPECT_EQ(nullptr, adapter);
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_set_lora_adapter(nullptr, nullptr, 1.0f));
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_unload_lora_adapter(nullptr, nullptr));
}

TEST_F(LlamafuNativeTest, DetectsImageFormatFromMagicBytes) {
    const unsigned char jpeg[] = {0xFF, 0xD8, 0xFF, 0xE0, 0x00, 0x10};
    const unsigned char png[] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    const unsigned char bmp[] = {'B', 'M', 0x00, 0x00};
    const unsigned char webp[] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'E', 'B', 'P'};
    const unsigned char junk[] = {0x01, 0x02, 0x03, 0x04};

    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_JPEG, llamafu_image_detect_format_from_data(jpeg, sizeof(jpeg)));
    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_PNG, llamafu_image_detect_format_from_data(png, sizeof(png)));
    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_BMP, llamafu_image_detect_format_from_data(bmp, sizeof(bmp)));
    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_WEBP, llamafu_image_detect_format_from_data(webp, sizeof(webp)));
    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_AUTO, llamafu_image_detect_format_from_data(junk, sizeof(junk)));

    // Too short or missing data is "unknown", not a crash.
    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_AUTO, llamafu_image_detect_format_from_data(jpeg, 3));
    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_AUTO, llamafu_image_detect_format_from_data(nullptr, 100));
}

TEST_F(LlamafuNativeTest, ImageFormatStringRoundTrip) {
    EXPECT_STREQ("jpeg", llamafu_image_format_to_string(LLAMAFU_IMAGE_FORMAT_JPEG));
    EXPECT_STREQ("png", llamafu_image_format_to_string(LLAMAFU_IMAGE_FORMAT_PNG));
    EXPECT_STREQ("unknown", llamafu_image_format_to_string(static_cast<LlamafuImageFormat>(99)));

    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_JPEG, llamafu_image_format_from_string("JPG"));
    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_RGBA32, llamafu_image_format_from_string("rgba"));
    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_AUTO, llamafu_image_format_from_string("tiff"));
    EXPECT_EQ(LLAMAFU_IMAGE_FORMAT_AUTO, llamafu_image_format_from_string(nullptr));
}

TEST_F(LlamafuNativeTest, JsonValidateChecksArgumentsAndBalance) {
    bool valid = false;
    char* error = nullptr;
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_json_validate(nullptr, "{}", &valid, &error));
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_json_validate("{}", nullptr, &valid, &error));
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_json_validate("{}", "{}", nullptr, &error));

    ASSERT_EQ(LLAMAFU_SUCCESS, llamafu_json_validate("{\"a\": [1, \"}\"]}", "{}", &valid, &error));
    EXPECT_TRUE(valid);
    llamafu_free_string(error);
    error = nullptr;

    ASSERT_EQ(LLAMAFU_SUCCESS, llamafu_json_validate("{\"a\": [1, 2}", "{}", &valid, &error));
    EXPECT_FALSE(valid);
    llamafu_free_string(error);
}

TEST_F(LlamafuNativeTest, SchemaToGrammarProducesRootRule) {
    char* grammar = nullptr;
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_schema_to_grammar(nullptr, &grammar));
    EXPECT_EQ(LLAMAFU_ERROR_INVALID_PARAM, llamafu_schema_to_grammar("{}", nullptr));

    ASSERT_EQ(LLAMAFU_SUCCESS, llamafu_schema_to_grammar("{\"type\": \"object\"}", &grammar));
    ASSERT_NE(nullptr, grammar);
    EXPECT_NE(nullptr, std::strstr(grammar, "root ::="));
    llamafu_free_string(grammar);
}

TEST_F(LlamafuNativeTest, SamplerChainWithoutModel) {
    LlamafuSampler chain = llamafu_sampler_chain_init();
    ASSERT_NE(nullptr, chain);
    LlamafuSampler top_k = llamafu_sampler_init_top_k(40);
    LlamafuSampler greedy = llamafu_sampler_init_greedy();
    ASSERT_NE(nullptr, top_k);
    ASSERT_NE(nullptr, greedy);
    llamafu_sampler_chain_add(chain, top_k);
    llamafu_sampler_chain_add(chain, greedy);
    llamafu_sampler_reset(chain);
    // The chain owns the samplers added to it.
    llamafu_sampler_free(chain);

    // Penalties with a negative window are rejected.
    EXPECT_EQ(nullptr, llamafu_sampler_init_penalties(0, 0, 0, -1, 1.1f, 0.0f, 0.0f, false, false));
}

TEST_F(LlamafuNativeTest, FreeFunctionsAcceptNull) {
    llamafu_free(nullptr);
    llamafu_free_string(nullptr);
    llamafu_free_tokens(nullptr);
    llamafu_free_embeddings(nullptr);

    char* s = static_cast<char*>(std::malloc(8));
    ASSERT_NE(nullptr, s);
    std::strcpy(s, "test");
    llamafu_free_string(s);

    auto* tokens = static_cast<LlamafuToken*>(std::malloc(sizeof(LlamafuToken) * 4));
    ASSERT_NE(nullptr, tokens);
    llamafu_free_tokens(tokens);

    auto* embd = static_cast<float*>(std::malloc(sizeof(float) * 16));
    ASSERT_NE(nullptr, embd);
    llamafu_free_embeddings(embd);
}

}  // namespace
