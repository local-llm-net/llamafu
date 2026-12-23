# Llamafu

[![pub package](https://img.shields.io/pub/v/llamafu.svg)](https://pub.dev/packages/llamafu)
[![pub likes](https://img.shields.io/pub/likes/llamafu)](https://pub.dev/packages/llamafu)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![Platform](https://img.shields.io/badge/platform-android%20%7C%20ios-lightgrey.svg)](https://flutter.dev)
[![Dart 3](https://img.shields.io/badge/Dart-3.1+-00B4AB.svg)](https://dart.dev)
[![Flutter 3](https://img.shields.io/badge/Flutter-3.10+-02569B.svg)](https://flutter.dev)
[![llama.cpp](https://img.shields.io/badge/powered%20by-llama.cpp-orange.svg)](https://github.com/ggml-org/llama.cpp)

**Run AI models directly on mobile devices. No cloud. No latency. Complete privacy.**

Llamafu runs LLMs entirely on-device — no cloud, no latency, complete privacy — with vision, tool-calling, and streaming powered by llama.cpp over Dart FFI.

**[Docs](https://github.com/local-llm-net/llamafu/tree/main/documentation/docs)** · **[GitHub](https://github.com/local-llm-net/llamafu)** · **[pub.dev](https://pub.dev/packages/llamafu)** · [local-llm.net](https://www.local-llm.net) (project site and hosted docs coming soon)

Llamafu is a Flutter FFI plugin that brings the power of large language models to your mobile apps. Built on [llama.cpp](https://github.com/ggml-org/llama.cpp), it delivers high-performance inference with support for text generation, vision, tool calling, and more—all running locally on the device.

![Terminal: llamafu's real-model integration tests loading Qwen2.5 0.5B Instruct (Q4_K_M GGUF) through Dart FFI, printing model info, a benchmark at about 28 tokens/s generation, a chat turn answering "What is 2+2?" with "4", and "All tests passed!"](docs/images/llamafu-real-model-test.png)

*Real run of `test/integration/llamafu_real_model_test.dart` against Qwen2.5 0.5B Instruct on a Linux desktop CPU, using the desktop `libllamafu.so` from a Release CMake build of this repo (llama.cpp log lines omitted).*

## Why Llamafu?

| Feature | Benefit |
|---------|---------|
| **100% On-Device** | No API keys, no network calls, works offline |
| **Privacy First** | Data never leaves the device |
| **Low Latency** | No round-trip to cloud servers |
| **Cost Effective** | No per-token API charges |

### Alternatives

[fllama](https://github.com/Telosnex/fllama) and [llama_cpp_dart](https://pub.dev/packages/llama_cpp_dart) also bring
llama.cpp to Dart and Flutter. Google's [MediaPipe LLM Inference API](https://ai.google.dev/edge/mediapipe/solutions/genai/llm_inference)
is an on-device runtime for Android, iOS and the web that uses its own model bundles rather than GGUF. Llamafu runs
GGUF files through llama.cpp over Dart FFI, with vision models, GBNF grammars, LoRA hot-swapping and embeddings in one
package.

## Features

**Core Capabilities**
- Text generation with streaming support
- Chat completions with conversation history
- Embeddings generation for semantic search

**Advanced AI**
- Vision/multimodal (images, audio) with LLaVA, Qwen2-VL
- Tool definitions for tool calling / function calling (see [Tool Calling](#tool-calling))
- Structured output (JSON) via grammar constraints
- Grammar-constrained generation (GBNF)

**Customization**
- LoRA adapter loading and hot-swapping
- Sampling controls (temperature per call; composable greedy, top-k, top-p, min-p and temperature sampler chains)
- Configurable context size and threading

**Platform Support**
- Android (API 21+) and iOS (13.0+) — see [Supported versions](docs/SUPPORT.md)
- Optimized native code via FFI
- Optional GPU offload (`useGpu: true`; Metal on iOS)

[![The llamafu website features page, listing core inference capabilities such as streaming text generation and chat with history](docs/images/llamafu-website-features.png)](https://github.com/local-llm-net/llamafu/tree/main/documentation/docs)

## Requirements

| Platform | Minimum Version |
|----------|-----------------|
| Flutter | 3.10.0+ |
| Dart SDK | 3.1.0+ |
| Android | API 21+ (Android 5.0), NDK 21+ |
| iOS | 12.0+, Xcode 14+ |

Models must be in [GGUF format](https://github.com/ggml-org/ggml/blob/master/docs/gguf.md). Quantized versions (Q4_K_M, Q8_0) recommended for mobile.

## Installation

```bash
flutter pub add llamafu
```

Or add manually to `pubspec.yaml`:

```yaml
dependencies:
  llamafu: ^0.1.0
```

## Quick Start

```dart
import 'package:llamafu/llamafu.dart';

void main() async {
  // Load a GGUF model
  final llamafu = await Llamafu.init(
    modelPath: '/path/to/model.gguf',
    threads: 4,
    contextSize: 2048,
  );

  // Generate text
  final result = await llamafu.complete(
    prompt: 'Explain quantum computing in simple terms:',
    maxTokens: 256,
    temperature: 0.7,
  );

  print(result);

  // Always clean up resources
  llamafu.close();
}
```

That's it! The model runs entirely on the device—no internet required.

## Documentation

| Guide | Description |
|-------|-------------|
| [Getting Started](docs/getting-started.md) | Installation and first steps |
| [Model Guide](docs/model-guide.md) | Choosing and obtaining models |
| [High-Level APIs](docs/high-level-apis.md) | Chat, LoRA, and multimodal |
| [Tool Calling](docs/tool-calling.md) | Function calling and JSON output |
| [Performance Guide](docs/performance-guide.md) | Memory and speed optimization |
| [API Reference](docs/api-reference.md) | Complete API documentation |
| [Architecture](docs/architecture.md) | Technical design (for contributors) |
| [Building](docs/building.md) | Build from source |
| [Contributing](docs/contributing.md) | Development guidelines |

---

## Usage Examples

### Text Generation

```dart
final result = await llamafu.complete(
  prompt: 'Write a function to sort an array:',
  maxTokens: 300,
  temperature: 0.7,
);
```

### Streaming

```dart
await for (final token in llamafu.completeStream(
  prompt: 'Explain on-device AI:',
  maxTokens: 256,
)) {
  stdout.write(token); // import 'dart:io';
}
```

### Multimodal (Vision)

```dart
// Load vision model with projection
final llamafu = await Llamafu.init(
  modelPath: '/path/to/llava-model.gguf',
  mmprojPath: '/path/to/mmproj.gguf',
);

final result = await llamafu.multimodalComplete(
  prompt: 'Describe this image:',
  mediaInputs: [
    MediaInput(type: MediaType.image, data: '/path/to/image.jpg'),
  ],
  maxTokens: 200,
);
```

### LoRA Adapters

```dart
// Load and apply adapter
final adapter = await llamafu.loadLoraAdapter('/path/to/adapter.gguf');
await llamafu.applyLoraAdapter(adapter, scale: 0.8);

// Generate with adapter
final result = await llamafu.complete(
  prompt: 'Translate to French: Hello',
  maxTokens: 50,
);

// Remove adapter
await llamafu.removeLoraAdapter(adapter);
```

### Structured Output

```dart
const jsonGrammar = '''
root ::= object
object ::= "{" ws string ":" ws value "}" ws
string ::= "\\"" [a-zA-Z]+ "\\""
value ::= string | number
number ::= [0-9]+
ws ::= [ ]*
''';

final result = await llamafu.completeWithGrammar(
  prompt: 'Generate user data:',
  grammarStr: jsonGrammar,
  grammarRoot: 'root',
  maxTokens: 100,
);
```

### Tool Calling

The Dart package provides typed tool definitions (`Tool`, `ToolBuilder`, `ToolChoice`), a `ToolCall` result type and a `JsonSchemaBuilder`:

```dart
final weatherTool = ToolBuilder('get_weather', 'Get weather for a location')
    .addString('location', 'City name, e.g. "Paris"', required: true)
    .build();

print(weatherTool.toJson());

// Parse a tool call the model emitted as JSON (import 'dart:convert')
final call = ToolCall.fromJson(jsonDecode(output) as Map<String, dynamic>);
print(call.name);       // get_weather
print(call.arguments);  // {location: Paris}
```

> **Note:** Grammar-driven tool-call generation (`llamafu_generate_tool_call`) and schema-to-grammar JSON generation (`llamafu_generate_json`) are implemented in the native C API but are not yet exposed as `Llamafu` methods in Dart. From Dart, use `completeWithGrammar` (above) to guarantee well-formed output. `generateStructured()` is prompt-guided only and does not enforce the schema yet. See [docs/tool-calling.md](docs/tool-calling.md) for the planned API.

### Tokenization, Embeddings and Model Info

```dart
// Tokenize
final tokens = llamafu.tokenize('Hello world');
print('Token count: ${tokens.length}');

// Detokenize
final text = llamafu.detokenize(tokens);

// Embeddings (Float32List)
final embedding = llamafu.getEmbeddings('Hello world');

// Model info
final info = llamafu.getModelInfo();
print('Vocab: ${info.vocabSize}');
print('Context: ${info.contextLength}');
```

## Supported Models

Works with any GGUF-format model. Popular choices for mobile:

| Category | Models |
|----------|--------|
| **General** | LLaMA 3, Mistral, Phi-3, Qwen2, Gemma 2 |
| **Code** | Code LLaMA, DeepSeek Coder, StarCoder2 |
| **Vision** | LLaVA, Qwen2-VL, Moondream |
| **Small/Fast** | Phi-3 Mini, TinyLlama, Gemma 2B |

**Recommended quantizations for mobile:** Q4_K_M (best quality/size), Q4_0 (fastest), Q8_0 (highest quality)

Find models at [Hugging Face](https://huggingface.co/models?library=gguf) or convert your own with [llama.cpp](https://github.com/ggml-org/llama.cpp).

---

## For Developers

### Building from Source

```bash
# Clone with submodules
git clone --recursive https://github.com/local-llm-net/llamafu.git
cd llamafu

# Setup development environment
make setup

# Build and test
make build
make test
```

![Terminal: flutter test running the comprehensive Dart test suite, ending with "+53: All tests passed!"](docs/images/llamafu-unit-tests.png)

**Platform-specific builds:**

```bash
make build-android    # Android native libraries (NDK)
make build-ios        # flutter build ios --no-codesign for the example app
make build-local      # Local dev build with GPU support
```

### Project Structure

```
llamafu/
├── lib/src/
│   ├── llamafu_base.dart       # Core Dart API (Llamafu class)
│   ├── llamafu_bindings.dart   # FFI bindings (dart:ffi)
│   ├── chat.dart               # Chat helpers
│   ├── lora.dart               # LoRA adapter helpers
│   ├── multimodal.dart         # Vision / audio helpers
│   └── tool_calling.dart       # Tool and JSON schema types
├── android/src/main/cpp/
│   ├── llamafu.h               # C API header
│   └── llamafu.cpp             # Native implementation
├── ios/Classes/                # iOS native code
├── llama.cpp/                  # llama.cpp submodule (inference engine)
├── test/                       # Comprehensive test suite
├── tools/                      # Build and test scripts
├── example/                    # Example Flutter app
└── docs/                       # Documentation
```

### Architecture

```
┌─────────────────────────────────────────────────────────┐
│                    Your Flutter App                      │
├─────────────────────────────────────────────────────────┤
│              Llamafu Dart API (lib/src/)                │
│         High-level, type-safe, async interface          │
├─────────────────────────────────────────────────────────┤
│           FFI Bindings (llamafu_bindings.dart)          │
│              dart:ffi ↔ Native C bridge                 │
├─────────────────────────────────────────────────────────┤
│            Native C++ Layer (llamafu.cpp)               │
│              RAII, memory safety, validation            │
├─────────────────────────────────────────────────────────┤
│                    llama.cpp Engine                      │
│        High-performance inference, GGUF loading         │
└─────────────────────────────────────────────────────────┘
```

### Performance Tips

- **Use quantized models** — Q4_K_M offers the best quality/size tradeoff for mobile
- **Right-size context** — Smaller context = less memory (start with 2048, increase if needed)
- **Tune threading** — `threads: Platform.numberOfProcessors - 1` is a good default
- **Clean up resources** — Always call `close()` when done to free native memory
- **Stream responses** — Use streaming for better perceived performance in chat UIs

### Error Handling

```dart
try {
  final result = await llamafu.complete(prompt: input, maxTokens: 200);
} on ArgumentError catch (e) {
  // Invalid input: bad prompt, maxTokens out of range, missing model file, ...
  print('Invalid argument: ${e.message}');
} on Exception catch (e) {
  // Native failures surface as Exception('Failed to ...: <code>'),
  // where <code> maps to an ErrorCode (e.g. ErrorCode.fromValue(-3) == ErrorCode.modelLoadFailed)
  print('Inference failed: $e');
}
```

---

## Contributing

Contributions are welcome! See [docs/contributing.md](docs/contributing.md) for guidelines.

```bash
# Run the full test suite
make test

# Format and lint
dart format . && dart analyze
```

## Support

- **Issues:** [GitHub Issues](https://github.com/local-llm-net/llamafu/issues)
- **Docs:** [documentation/docs](https://github.com/local-llm-net/llamafu/tree/main/documentation/docs) · in-repo [docs/](docs/) (hosted docs at docs.local-llm.net coming soon)
- **Contact:** [contact@local-llm.net](mailto:contact@local-llm.net)

## License

MIT License. See [LICENSE](LICENSE) for details.

---

## Acknowledgments

Built on the shoulders of giants:

- [llama.cpp](https://github.com/ggml-org/llama.cpp) — The inference engine that makes this possible
- [ggml](https://github.com/ggml-org/ggml) — Tensor library for efficient ML computation

## Which local-llm.net project should I use?

| If you want to... | Use |
|---|---|
| Run local models today: a production server and in-process bindings, backed by llama.cpp | [mullama](https://github.com/local-llm-net/mullama) |
| Run many model architectures in pure Rust | [unillm](https://github.com/local-llm-net/unillm) |
| Understand GPU serving, with every inference step an inspectable micro-op | [rullur](https://github.com/local-llm-net/rullur) |
| Measure honestly: evaluation methodology and AOT-compiled deployment bundles | [smid](https://github.com/local-llm-net/smid) |
| Run GGUF models from .NET | [llmdot](https://github.com/local-llm-net/llmdot) |
| Run models on-device in a Flutter / mobile app | [llamafu](https://github.com/local-llm-net/llamafu) |
| Use a desktop app to chat with local models and your documents | [clowd](https://github.com/local-llm-net/clowd) |
| Explore an experiment: LLM inference in a bare-metal unikernel | [cllm](https://github.com/local-llm-net/cllm) |
| Learn how LLMs work by building one | [zigllm](https://github.com/local-llm-net/zigllm) |

---

## Part of the local-llm.net stack

**[local-llm.net](https://www.local-llm.net)** builds open-source LLM inference for every language and every device — *LLM inference, everywhere.* This project is one of nine:

| Project | Language | What it does |
|---|---|---|
| [mullama](https://github.com/local-llm-net/mullama) | Python · Node · Go · PHP · Rust · C | Local LLM runtime & server, drop-in Ollama alternative |
| [unillm](https://github.com/local-llm-net/unillm) | Rust | Modular pure-Rust inference runtime, 47 architectures implemented (LLaMA validated with real weights) |
| **llamafu** *(this project)* | Dart / Flutter | On-device inference for mobile apps |
| [llmdot](https://github.com/local-llm-net/llmdot) | C# / .NET | Local GGUF inference for the .NET ecosystem |
| [cllm](https://github.com/local-llm-net/cllm) | C | Bare-metal unikernel — boots and serves HTTP; linking inference in is in progress |
| [zigllm](https://github.com/local-llm-net/zigllm) | Zig | Learn LLMs by building one, from tensors to text |
| [clowd](https://github.com/local-llm-net/clowd) | Rust / Tauri | CPU-first desktop AI assistant with document RAG and MCP tools |
| [rullur](https://github.com/local-llm-net/rullur) | Rust | Transparent inference engine, every step an inspectable micro-op |
| [smid](https://github.com/local-llm-net/smid) | Rust | Compile a known LLM deployment into an immutable .smid bundle |

🌐 [www.local-llm.net](https://www.local-llm.net) · 📚 docs.local-llm.net (coming soon) · 🐙 [github.com/local-llm-net](https://github.com/local-llm-net)
