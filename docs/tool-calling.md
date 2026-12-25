# Tool Calling and JSON Output

This page covers the Dart helpers llamafu ships for tool calling (function calling) and JSON output, and how to use them with the generation methods that exist today.

## Current status

| What | Dart API today |
|------|----------------|
| Tool and schema definitions | `Tool`, `ToolBuilder`, `JsonSchemaBuilder` |
| Parsing a tool call from model output | `ToolCall.fromJson` |
| Tool choice and request settings | `ToolChoice`, `ToolCallParams`, `JsonParams` (plain data classes) |
| Conversation messages with tool results | `Message`, `MessageRole` |
| Text generation | `Llamafu.complete`, `Llamafu.completeStream` |
| Grammar-constrained generation | `Llamafu.completeWithGrammar`, `Llamafu.completeWithGrammarStream` |
| Prompted JSON output | `Llamafu.generateStructured` |
| JSON schema validation | `Llamafu.validateJsonSchema` |

Limitations to know about:

- **No one-call tool-calling or JSON-generation method in Dart yet.** The native library declares `llamafu_generate_tool_call`, `llamafu_generate_json` and `llamafu_schema_to_grammar`, but they have no Dart bindings. `ToolCallParams` and `JsonParams` are not passed to any `Llamafu` method. Until bindings exist, describe the tools in the prompt, call `complete`, and parse the reply yourself (see below).
- **`completeWithGrammar` does not enforce the grammar yet.** The native `llamafu_complete_with_grammar` currently falls back to plain completion, so the output may not match the grammar.
- **`generateStructured` does not enforce `schema`.** It appends an instruction such as "Respond with valid JSON only" to the prompt and runs a normal completion.
- **`validateJsonSchema` is a stub.** It always reports the JSON as valid. Check required fields and types in Dart.

All of these are in `lib/src/tool_calling.dart` and `lib/src/llamafu_base.dart`, exported from `package:llamafu/llamafu.dart`.

## Defining tools

### `Tool`

```dart
import 'package:llamafu/llamafu.dart';

const weatherTool = Tool(
  name: 'get_weather',
  description: 'Get the current weather for a location',
  parameters: {
    'type': 'object',
    'properties': {
      'location': {'type': 'string', 'description': 'City name, e.g. "Paris"'},
      'unit': {
        'type': 'string',
        'enum': ['celsius', 'fahrenheit'],
      },
    },
    'required': ['location'],
  },
);

print(weatherTool.toJson()); // {name: get_weather, description: ..., parameters: {...}}
```

### `ToolBuilder`

`ToolBuilder` builds the same `Tool` with an object schema. It has `addString`, `addInteger`, `addNumber`, `addBoolean` and `addEnum`. Each takes a name and a description, plus an optional `required:` flag.

```dart
final weatherTool = ToolBuilder('get_weather', 'Get weather for a location')
    .addString('location', 'City name', required: true)
    .addEnum('unit', 'Temperature unit', ['celsius', 'fahrenheit'])
    .build();

final searchTool = ToolBuilder('search_web', 'Search the web')
    .addString('query', 'Search query', required: true)
    .addInteger('num_results', 'Number of results')
    .build();
```

### `ToolChoice`

`ToolChoice` records how a tool should be chosen: `ToolChoice.auto()`, `ToolChoice.none()`, `ToolChoice.required()` or `ToolChoice.specific('get_weather')`. It exposes `type` (a `ToolChoiceType`) and `toolName`. No generation method reads it yet. Use it to shape your prompt.

## Calling tools with `complete`

Describe the tools in the prompt, ask for a JSON reply, and parse it with `ToolCall.fromJson`. Use a low temperature for more predictable output.

```dart
import 'dart:convert';

import 'package:llamafu/llamafu.dart';

Future<ToolCall?> askForToolCall(
  Llamafu llamafu,
  String userInput,
  List<Tool> tools,
) async {
  final prompt = StringBuffer()
    ..writeln('You can call one of these tools:')
    ..writeln(jsonEncode([for (final t in tools) t.toJson()]))
    ..writeln('Reply with only a JSON object of the form '
        '{"name": "<tool name>", "arguments": {...}}.')
    ..writeln()
    ..writeln('User: $userInput');

  final reply = await llamafu.complete(
    prompt: prompt.toString(),
    maxTokens: 200,
    temperature: 0.1,
  );

  // Models often wrap JSON in extra text; keep the outermost object.
  final start = reply.indexOf('{');
  final end = reply.lastIndexOf('}');
  if (start < 0 || end <= start) return null;

  try {
    final call = ToolCall.fromJson(
      jsonDecode(reply.substring(start, end + 1)) as Map<String, dynamic>,
    );
    final known = tools.any((t) => t.name == call.name);
    return known ? call : null;
  } on FormatException {
    return null; // Not valid JSON.
  } on TypeError {
    return null; // Missing "name" or arguments that are not an object.
  }
}
```

The model must already be loaded:

```dart
final llamafu = await Llamafu.init(
  modelPath: '/path/to/model.gguf',
  threads: 4,
  contextSize: 2048,
);

final call = await askForToolCall(
  llamafu,
  "What's the weather in Tokyo?",
  [weatherTool, searchTool],
);
if (call != null && call.name == 'get_weather') {
  print(call.arguments['location']); // e.g. Tokyo
}

llamafu.close();
```

### `ToolCall`

`ToolCall` has `id`, `name` and `arguments` (a `Map<String, dynamic>`).

`ToolCall.fromJson` accepts `arguments` either as a map or as a JSON string, and throws a `FormatException` if that string is not valid JSON. If `id` is missing, it generates one (`call_<milliseconds>`). `toJson()` converts the call back to a map.

## Conversations with tool results

`Message` represents one turn:

- `Message.system`, `Message.user` and `Message.assistant` take the turn's text.
- `Message.toolCall(call)` records the model's tool call.
- `Message.toolResult(toolCallId:, name:, result:)` records the tool's output.

`toJson()` returns `{'role': ..., 'content': ...}`, plus `tool_call` or `tool_call_id` where set.

No `Llamafu` method takes a `List<Message>`. To continue a conversation, render the messages into a prompt yourself:

```dart
final messages = <Message>[
  Message.system('You are a helpful assistant with access to tools.'),
  Message.user("What's the weather in London?"),
  Message.toolCall(call),
  Message.toolResult(
    toolCallId: call.id,
    name: call.name,
    result: '{"temperature": 14, "unit": "celsius"}',
  ),
];

final prompt = messages.map((m) {
  final json = m.toJson();
  final toolCall = json['tool_call'];
  return toolCall != null
      ? '${json['role']}: [tool call] ${jsonEncode(toolCall)}'
      : '${json['role']}: ${json['content']}';
}).join('\n');

final answer = await llamafu.complete(prompt: '$prompt\nassistant:', maxTokens: 200);
```

For multi-turn chat without tools, see the `Chat` class in [High-level APIs](high-level-apis.md).

## JSON output

### Building a schema with `JsonSchemaBuilder`

`JsonSchemaBuilder` has `addString`, `addInteger`, `addNumber`, `addBoolean` and `addArray`. Each takes a name, plus an optional `required:` flag; `addArray` also takes an `items` schema. `build()` returns an object schema as a `Map<String, dynamic>`.

```dart
final schema = JsonSchemaBuilder()
    .addString('name', required: true)
    .addInteger('age', required: true)
    .addString('email')
    .addArray('tags', {'type': 'string'})
    .build();
// {type: object, properties: {...}, required: [name, age]}
```

### Generating JSON

`generateStructured` is synchronous. It returns the model's text after asking for JSON in the prompt. Put the schema in the prompt yourself and check the result:

```dart
final schemaJson = jsonEncode(schema);
final text = llamafu.generateStructured(
  'Extract the person as JSON matching this schema: $schemaJson\n'
  'Text: John Smith is 32 years old.',
  format: OutputFormat.json,
);

final start = text.indexOf('{');
final end = text.lastIndexOf('}');
final person = start >= 0 && end > start
    ? jsonDecode(text.substring(start, end + 1)) as Map<String, dynamic>
    : null;

// Check what you rely on; validateJsonSchema does not check yet.
if (person == null || person['name'] is! String || person['age'] is! int) {
  // Retry, or fall back.
}
```

You can do the same with `complete` and your own prompt. On a failed generation, `generateStructured` returns `{}`, so treat an empty object as a failure.

### Grammars

`completeWithGrammar` and `completeWithGrammarStream` take a GBNF grammar (`grammarStr`, `grammarRoot`) along with `prompt`, `maxTokens` and `temperature`. The native library does not apply that grammar yet (see [Current status](#current-status)), so parse and check the output as above. `createGrammarSampler(grammarStr, grammarRoot)` creates a native grammar sampler for lower-level use.

## Errors

llamafu has no exception type of its own:

- **`ArgumentError`:** invalid arguments, such as an invalid or oversized prompt, `maxTokens` or `temperature` out of range, or a model file that does not exist.
- **`Exception`:** a native call fails. The message carries the error number, for example `Failed to complete: <code>`. `ErrorCode.fromValue(code)` maps that number to an `ErrorCode`.
- **`FormatException` or `TypeError`:** `ToolCall.fromJson` gets bad input (see above).

## Model compatibility

Models trained for tool use, such as Llama 3 Instruct, Mistral Instruct, Hermes 2 Pro and Functionary, follow "reply with JSON" instructions more reliably. llamafu does not apply model-specific tool prompt formats for you. Write the prompt in the format your model expects.

## Related documentation

- [API Reference](api-reference.md)
- [High-level APIs](high-level-apis.md)
- [Getting Started](getting-started.md)
