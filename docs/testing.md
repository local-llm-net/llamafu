# How to help test llamafu

You don't need to write code to help llamafu. Running it on your own machine and telling us what happened is one of the most useful contributions there is: it shows where llamafu works, where it breaks, and how fast it is on hardware we don't have.

## What to run

Install llamafu with `git clone --recursive`, `make setup`, then `make build-android` or `make build-ios` (see [Building from Source](../README.md#building-from-source)). Then:

1. Run the example app (`example/`) on your device
2. Copy a small GGUF to the device, enter its path and generate 128 tokens
3. Note load time, tokens/s and whether the app was killed for memory

Write down the tokens/s, peak memory and load time if they're shown, plus every step that didn't work as documented.

## How to report

- **Open a [Test report](https://github.com/local-llm-net/llamafu/issues/new?template=test-report.yml)** issue. The form asks for OS, CPU, GPU, RAM, version, model, command, tokens/s, result and logs, and labels it `test-report`.
- Or comment on the **[community test matrix](https://github.com/local-llm-net/llamafu/issues/32)** with the same details; it tracks which platforms have been tested.
- If something is clearly a bug (a crash, wrong output, an error message), a bug report with the logs is even better.

Reports that say "it works" are as valuable as failures.

## What we're especially looking for

- Operating systems and CPU architectures that CI doesn't cover (Windows, macOS, ARM64)
- Low-memory machines (8 GB RAM or less)
- Popular models and quantizations not mentioned in the README
- Install friction on a clean machine

Issues labelled [`testing`](https://github.com/local-llm-net/llamafu/labels/testing) list specific things to try, and some of them are about writing tests if you'd rather code.
