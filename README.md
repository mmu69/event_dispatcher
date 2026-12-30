# ESPHome Event Dispatcher

A lightweight, local message bus for **decoupling ESPHome packages and custom components**.

**Status:** The extended component has compiled successfully in the author's project. Runtime behavior and portability across ESPHome versions still need testing.

## Why?

Modular ESPHome projects often split functionality across YAML packages: a schedule loader, thermostat, week view, and heating controller. Direct calls to another package's scripts, or using a template switch as a notification flag, make those packages depend on each other.

With this component, a producer publishes a named event or changes a retained value. Independent consumers subscribe to that name. The producer does not need to know which packages are listening. For example, a schedule loader emits `schedule.updated` after loading data, and a week view redraws itself in response.

**Scope:** This is an in-process dispatcher on one ESPHome device, not an MQTT broker, a Home Assistant event entity, or cross-device messaging.

## Features

| Channel | Publish action | Trigger | C++ read |
|---|---|---|---|
| Event (no payload) | `event_dispatcher.publish` | `on_event` | Not retained |
| Tri-state (`ON`, `OFF`, `UNKNOWN`) | `event_dispatcher.set_state` | `on_state` | `get_state()` / `has_state()` |
| Float (including `NaN`) | `event_dispatcher.set_value` | `on_value` | `get_value()` / `has_value()` |
| Text (including empty string) | `event_dispatcher.set_text` | `on_text` | `get_text()` / `has_text()` |

`event_dispatcher.clear_text` marks text as unknown.

## Install and try it

Put these files in your ESPHome configuration directory:

```text
components/event_dispatcher/__init__.py
components/event_dispatcher/event_dispatcher.h
components/event_dispatcher/event_dispatcher.cpp
example.yaml
```

The ready-to-run [example.yaml](example.yaml) configures an ESP32 (`esp32dev`), enables the logger, registers the local external component, and publishes all four message types at boot. Adjust the board to your device, then validate and flash with ESPHome. No Home Assistant connection is required for this example.

## YAML API

Declare a single dispatcher and its subscribers:

```yaml
event_dispatcher:
  id: cv_events
  on_event:
    - event: schedule.updated
      then:
        - logger.log: "Schedule updated"
  on_state:
    - state: heating.active
      then:
        - lambda: |-
            ESP_LOGI("demo", "State: %d", static_cast<int>(state));
  on_value:
    - value: heating.temperature
      then:
        - lambda: |-
            if (std::isnan(value)) {
              ESP_LOGI("demo", "Temperature unknown");
            } else {
              ESP_LOGI("demo", "Temperature: %.1f", value);
            }
  on_text:
    - text: heating.mode
      then:
        - lambda: |-
            ESP_LOGI("demo", "Mode: %s, known=%d", text.c_str(), known);
```

Publish from any automation's `then:` list:

```yaml
then:
  - event_dispatcher.publish:
      id: cv_events
      event: schedule.updated
  - event_dispatcher.set_state:
      id: cv_events
      state: heating.active
      value: true
  - event_dispatcher.set_value:
      id: cv_events
      value: heating.temperature  # channel name
      data: 20.5                  # float payload
  - event_dispatcher.set_text:
      id: cv_events
      text: heating.mode
      data: "automatic"
```

Additional values:

```yaml
# Explicitly unknown state
- event_dispatcher.set_state:
    id: cv_events
    state: heating.active
    value: unknown
# Explicitly unknown number
- event_dispatcher.set_value:
    id: cv_events
    value: heating.temperature
    data: nan
# Explicitly unknown text
- event_dispatcher.clear_text:
    id: cv_events
    text: heating.mode
```

State accepts YAML `true`/`false` and strings `on`, `off`, `unknown`. For text, `data: ""` is a **known empty string**, not unknown. `on_text` receives `text` and `known`; the other retained triggers receive `state` or `value` respectively.

## C++ API

Inside an ESPHome lambda, use the dispatcher ID:

```cpp
using esphome::event_dispatcher::State;

id(cv_events).publish("schedule.updated");
id(cv_events).set_state("heating.active", State::ON);
id(cv_events).set_state("heating.active", true);
id(cv_events).set_value("heating.temperature", 20.5f);
id(cv_events).set_text("heating.mode", "automatic");
id(cv_events).clear_text("heating.mode");

if (id(cv_events).has_state("heating.active")) {
  State state = id(cv_events).get_state("heating.active");
}
if (id(cv_events).has_value("heating.temperature")) {
  float temperature = id(cv_events).get_value("heating.temperature");
}
if (id(cv_events).has_text("heating.mode")) {
  std::string mode = id(cv_events).get_text("heating.mode");
}
```

## Design decisions

1. **Loose coupling:** Publishers describe what happened, not who should react. Consumers subscribe independently.
2. **Events vs retained values:** Events are delivered every time, without storage. State, float, and text are retained in RAM and can be queried at any time.
3. **One name, multiple types:** A `StoredValue` has independent state, float, and text fields. The same channel name can hold all three without interference between `on_state`, `on_value`, and `on_text`.
4. **Type-specific accessors:** `get_state`/`has_state`, `get_value`/`has_value`, and `get_text`/`has_text` avoid runtime type inspection.
5. **Change-only notifications:** The first publication triggers a callback, including `UNKNOWN` or `NaN`; an unchanged retained value does not. Two `NaN` values are treated as equal. Ordinary floats use exact equality, not a tolerance.
6. **Explicit unknowns:** An uninitialized state reads as `UNKNOWN`; an uninitialized float reads as `NaN`. `has_state()` and `has_value()` distinguish never-published from explicitly published unknown. `has_text()` is false for unknown text, including after `clear_text()`, while a known empty string is valid.
7. **No persistence:** Retained values are reset on reboot. Producers should initialize them; subscribers can query the current value without requiring a new notification. Registering a subscriber does not replay earlier changes.
8. **Synchronous local callbacks:** Listeners run during publication. Keep them short and avoid cyclic publish/update chains.
9. **No type/name registry:** Channel names are arbitrary strings; typos silently create different channels. Use consistent names.

## Limitations

- The YAML publishing actions currently accept **static payloads**, not templated lambda values. For dynamic data, call `set_state()`, `set_value()`, or `set_text()` from a lambda.
- The implementation uses `std::map<std::string, StoredValue>` and dynamically allocates memory for new channel names. Avoid unbounded or untrusted names and very large text values.
- `get_text()` returns `""` for unknown and known-empty text; use `has_text()` to distinguish them.
- No persistence, cross-device transport, queue, thread synchronization, or automatic Home Assistant entity exposure.
- If multiple packages configure the dispatcher, they must contribute to **one** `cv_events` instance. Verify that your package-merging pattern preserves all listeners.

## Automated on-device regression test

Flash [test-event-dispatcher.yaml](test-event-dispatcher.yaml) to a **dedicated test ESP32** with the component in `components/event_dispatcher/`. Open the ESPHome logs and look for `ALL TESTS PASSED`. Failures are logged as `FAIL:` and summarized as `TEST(S) FAILED`. The test exercises event delivery, tri-state changes, NaN handling, text clearing, and independence of types sharing one name. It does not modify a production heating controller. The test has not yet been executed on hardware.

## Testing checklist

- [x] Extended component compiled successfully in the original project.
- [ ] Existing `on_event` / `publish` still run on device.
- [ ] State sequence `ON, ON, OFF, UNKNOWN` triggers only on first/changed values.
- [ ] Float sequence `NaN, NaN, 20.5, 20.5, NaN` triggers only on first/changed values.
- [ ] Text sequence `"", "", "automatic", clear` reports correct `known` status.
- [ ] The same name used for state, value, and text remains independent.
- [ ] Reboot resets retained values until producers initialize them.
- [ ] Multiple package listeners receive the expected notifications.

## License

MIT, copyright © 2026 Mark Muller. See [LICENSE](LICENSE).

## References

- [ESPHome external components](https://esphome.io/components/external_components/)
- [ESPHome automation development](https://developers.esphome.io/architecture/components/automations/)
