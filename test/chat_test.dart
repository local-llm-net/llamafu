import 'package:flutter_test/flutter_test.dart';
import 'package:llamafu/src/chat.dart';

class FakeModel {
  final List<List<num>> calls = <List<num>>[];
  bool fail = false;

  Future<String> complete({
    required String prompt,
    required int maxTokens,
    required double temperature,
    required int topK,
    required double topP,
    required double repeatPenalty,
  }) async {
    calls.add(<num>[maxTokens, temperature, topK, topP, repeatPenalty]);
    if (fail) {
      throw StateError('completion failed');
    }
    return 'reply';
  }

  Stream<String> completeStream({
    required String prompt,
    required int maxTokens,
    required double temperature,
    int topK = 40,
    double topP = 0.95,
    double repeatPenalty = 1.1,
  }) async* {
    calls.add(<num>[maxTokens, temperature, topK, topP, repeatPenalty]);
    yield 'part';
    if (fail) {
      throw StateError('stream failed');
    }
    yield ' two';
  }
}

void main() {
  test('rejects nonpositive history before the first turn', () {
    for (final int limit in <int>[0, -1]) {
      final ChatConfig config =
          ChatConfigBuilder().systemPrompt('rules').maxHistory(limit).build();
      expect(() => Chat(FakeModel(), config: config), throwsArgumentError);
    }
  });

  test('a history of one can retain the system prompt', () async {
    final Chat chat = Chat(FakeModel(),
        config: const ChatConfig(systemPrompt: 'rules', maxHistory: 1));
    await chat.send('hello');
    expect(chat.history.single.content, 'rules');
  });

  test('both completion paths receive the same custom settings', () async {
    final FakeModel model = FakeModel();
    final Chat chat = Chat(model,
        config: const ChatConfig(
            maxTokens: 23,
            temperature: 0.4,
            topK: 7,
            topP: 0.6,
            repeatPenalty: 1.3));
    await chat.send('one');
    expect(await chat.sendStream('two').join(), 'part two');
    expect(model.calls, <List<num>>[
      <num>[23, 0.4, 7, 0.6, 1.3],
      <num>[23, 0.4, 7, 0.6, 1.3]
    ]);
    expect(chat.history.last.content, 'part two');
  });

  test('cancelling a partial response discards the turn', () async {
    final Chat chat = Chat(FakeModel());
    expect(await chat.sendStream('hello').take(1).join(), 'part');
    expect(chat.history, isEmpty);
  });

  for (final bool streaming in <bool>[false, true]) {
    test('failed turn preserves earlier messages (streaming: $streaming)',
        () async {
      final FakeModel model = FakeModel();
      final Chat chat = Chat(model);
      await chat.send('first');
      final List<ChatMessage> before = chat.history;
      model.fail = true;
      if (streaming) {
        await expectLater(chat.sendStream('second').join(), throwsStateError);
      } else {
        await expectLater(chat.send('second'), throwsStateError);
      }
      expect(chat.history, before);
    });
  }
}
