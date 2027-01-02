## Unreleased

- Fix: `Chat` rejects `maxHistory` below 1 and removes the pending user message
  when a turn fails. `sendStream` now uses the same sampling settings as
  `send` (#20).
- Fix: `llamafu_image_process` now returns one embedding per output token of
  the vision encoder (it used to allocate a single embedding), and reports the
  full length in `n_embeddings`.
- Fix: the native library links on macOS (the multimodal sources were
  incomplete).

## 0.1.0

- Initial public release
- Text generation with streaming support
- Chat completions with conversation history
- Vision/multimodal support (images, audio) with LLaVA, Qwen2-VL
- Tool calling / function calling
- Structured JSON output with schema validation
- Grammar-constrained generation (GBNF)
- LoRA adapter loading and hot-swapping
- Embeddings generation
- Cross-platform: Android (API 21+) and iOS (12.0+)
- Comprehensive documentation and examples

## 0.0.1

- Initial development release
- Basic text completion functionality
- Android and iOS support
- FFI bindings for Dart
- Multi-modal support (images, audio)
- LoRA adapter support
- Constrained generation with GBNF grammars
- Streaming output support
- Comprehensive API documentation
- Example application demonstrating all features
- Unit tests for core functionality