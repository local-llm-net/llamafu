import 'package:test/test.dart';
import 'package:llamafu/llamafu.dart';

void main() {
  group('ToolBuilder', () {
    test('builds an object schema with all property types', () {
      final tool = ToolBuilder('get_weather', 'Get the weather for a city')
          .addString('city', 'City name', required: true)
          .addInteger('days', 'Forecast days')
          .addNumber('latitude', 'Latitude')
          .addBoolean('detailed', 'Include details')
          .addEnum(
              'unit', 'Temperature unit', ['celsius', 'fahrenheit']).build();

      expect(tool.name, equals('get_weather'));
      expect(tool.description, equals('Get the weather for a city'));
      expect(
        tool.parameters,
        equals({
          'type': 'object',
          'properties': {
            'city': {'type': 'string', 'description': 'City name'},
            'days': {'type': 'integer', 'description': 'Forecast days'},
            'latitude': {'type': 'number', 'description': 'Latitude'},
            'detailed': {'type': 'boolean', 'description': 'Include details'},
            'unit': {
              'type': 'string',
              'description': 'Temperature unit',
              'enum': ['celsius', 'fahrenheit'],
            },
          },
          'required': ['city'],
        }),
      );
    });

    test('required properties are collected in order', () {
      final tool = ToolBuilder('book', 'Book a flight')
          .addString('from', 'Origin', required: true)
          .addString('to', 'Destination', required: true)
          .addString('note', 'Optional note')
          .build();

      expect(tool.parameters['required'], equals(['from', 'to']));
    });

    test('adding the same property twice does not duplicate required', () {
      final tool = ToolBuilder('search', 'Search')
          .addString('query', 'Search query', required: true)
          .addString('query', 'Search query, updated', required: true)
          .build();

      expect(tool.parameters['required'], equals(['query']));
      expect(
        tool.parameters['properties']['query']['description'],
        equals('Search query, updated'),
      );
    });

    test('tool serializes to JSON', () {
      final tool = ToolBuilder(
        'ping',
        'Ping',
      ).addString('host', 'Host name', required: true).build();

      expect(
        tool.toJson(),
        equals({
          'name': 'ping',
          'description': 'Ping',
          'parameters': {
            'type': 'object',
            'properties': {
              'host': {'type': 'string', 'description': 'Host name'},
            },
            'required': ['host'],
          },
        }),
      );
    });
  });

  group('JsonSchemaBuilder', () {
    test('builds an object schema with all property types', () {
      final schema = JsonSchemaBuilder()
          .addString('name', required: true)
          .addInteger('age')
          .addNumber('score')
          .addBoolean('active')
          .addArray('tags', {'type': 'string'}).build();

      expect(
        schema,
        equals({
          'type': 'object',
          'properties': {
            'name': {'type': 'string'},
            'age': {'type': 'integer'},
            'score': {'type': 'number'},
            'active': {'type': 'boolean'},
            'tags': {
              'type': 'array',
              'items': {'type': 'string'},
            },
          },
          'required': ['name'],
        }),
      );
    });

    test('adding the same property twice does not duplicate required', () {
      final schema = JsonSchemaBuilder()
          .addString('name', required: true)
          .addString('name', required: true)
          .build();

      expect(schema['required'], equals(['name']));
    });
  });

  group('ToolCall.fromJson', () {
    test('accepts arguments as a map', () {
      final call = ToolCall.fromJson({
        'id': 'call_1',
        'name': 'get_weather',
        'arguments': {'city': 'Perawang', 'days': 3},
      });

      expect(call.id, equals('call_1'));
      expect(call.name, equals('get_weather'));
      expect(call.arguments, equals({'city': 'Perawang', 'days': 3}));
    });

    test('accepts arguments as a JSON string', () {
      final call = ToolCall.fromJson({
        'id': 'call_2',
        'name': 'get_weather',
        'arguments': '{"city": "Perawang", "days": 3}',
      });

      expect(call.arguments, equals({'city': 'Perawang', 'days': 3}));
    });

    test('generates an id when missing', () {
      final call = ToolCall.fromJson({
        'name': 'ping',
        'arguments': <String, dynamic>{},
      });

      expect(call.id, startsWith('call_'));
    });

    test('malformed arguments string fails with a clear error', () {
      expect(
        () => ToolCall.fromJson({
          'id': 'call_3',
          'name': 'ping',
          'arguments': 'not json',
        }),
        throwsA(
          isA<FormatException>().having(
            (e) => e.message,
            'message',
            contains('Invalid JSON in tool call arguments'),
          ),
        ),
      );
    });

    test('round-trips through toJson and fromJson', () {
      const original = ToolCall(
        id: 'call_4',
        name: 'book',
        arguments: {'from': 'PKU', 'to': 'CGK', 'seats': 2},
      );

      final restored = ToolCall.fromJson(original.toJson());

      expect(restored.id, equals(original.id));
      expect(restored.name, equals(original.name));
      expect(restored.arguments, equals(original.arguments));
    });
  });

  group('Message.toJson', () {
    test('system message', () {
      expect(
        Message.system('You are helpful').toJson(),
        equals({'role': 'system', 'content': 'You are helpful'}),
      );
    });

    test('user message', () {
      expect(
        Message.user('Hello').toJson(),
        equals({'role': 'user', 'content': 'Hello'}),
      );
    });

    test('assistant message', () {
      expect(
        Message.assistant('Hi there').toJson(),
        equals({'role': 'assistant', 'content': 'Hi there'}),
      );
    });

    test('tool call message', () {
      const call = ToolCall(
        id: 'call_5',
        name: 'ping',
        arguments: {'host': 'example.com'},
      );

      expect(
        Message.toolCall(call).toJson(),
        equals({
          'role': 'assistant',
          'content': '',
          'tool_call': {
            'id': 'call_5',
            'name': 'ping',
            'arguments': {'host': 'example.com'},
          },
        }),
      );
    });

    test('tool result message', () {
      final message = Message.toolResult(
        toolCallId: 'call_5',
        name: 'ping',
        result: 'pong',
      );

      expect(
        message.toJson(),
        equals({'role': 'tool', 'content': 'pong', 'tool_call_id': 'call_5'}),
      );
    });
  });

  group('ToolChoice', () {
    test('factories set type and tool name', () {
      expect(const ToolChoice.auto().type, equals(ToolChoiceType.auto));
      expect(const ToolChoice.auto().toolName, isNull);
      expect(const ToolChoice.none().type, equals(ToolChoiceType.none));
      expect(const ToolChoice.required().type, equals(ToolChoiceType.required));

      final specific = ToolChoice.specific('get_weather');
      expect(specific.type, equals(ToolChoiceType.specific));
      expect(specific.toolName, equals('get_weather'));
    });
  });
}
