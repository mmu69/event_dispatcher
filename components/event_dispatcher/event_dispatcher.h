#pragma once
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace event_dispatcher {

enum class State : uint8_t { UNKNOWN = 0, OFF = 1, ON = 2 };

struct StoredValue {
  bool has_state{false};
  State state{State::UNKNOWN};
  bool has_value{false};
  float value{std::numeric_limits<float>::quiet_NaN()};
  bool has_text{false};
  std::string text;
};

class EventDispatcher : public Component {
 public:
  void publish(const std::string &event);
  void add_on_event_callback(std::function<void(const std::string &)> callback);
  void add_on_state_callback(std::function<void(const std::string &, State)> callback);
  void add_on_value_callback(std::function<void(const std::string &, float)> callback);
  void add_on_text_callback(std::function<void(const std::string &, const std::string &, bool)> callback);

  void set_state(const std::string &name, State state);
  void set_state(const std::string& name, bool state);
  State get_state(const std::string &name) const;
  bool has_state(const std::string &name) const;

  void set_value(const std::string &name, float value);
  float get_value(const std::string &name) const;
  bool has_value(const std::string &name) const;

  void set_text(const std::string &name, const std::string &text);
  void clear_text(const std::string &name);
  std::string get_text(const std::string &name) const;
  bool has_text(const std::string &name) const;

 protected:
  std::map<std::string, StoredValue> values_;
  CallbackManager<void(const std::string &)> event_callbacks_;
  CallbackManager<void(const std::string &, State)> state_callbacks_;
  CallbackManager<void(const std::string &, float)> value_callbacks_;
  CallbackManager<void(const std::string &, const std::string &, bool)> text_callbacks_;
};

class EventTrigger : public Trigger<> {
 public:
  EventTrigger(EventDispatcher *parent, const std::string &name) {
    parent->add_on_event_callback([this, name](const std::string &received) {
      if (received == name) this->trigger();
    });
  }
};
class StateTrigger : public Trigger<State> {
 public:
  StateTrigger(EventDispatcher *parent, const std::string &name) {
    parent->add_on_state_callback([this, name](const std::string &received, State state) {
      if (received == name) this->trigger(state);
    });
  }
};
class ValueTrigger : public Trigger<float> {
 public:
  ValueTrigger(EventDispatcher *parent, const std::string &name) {
    parent->add_on_value_callback([this, name](const std::string &received, float value) {
      if (received == name) this->trigger(value);
    });
  }
};
class TextTrigger : public Trigger<std::string, bool> {
 public:
  TextTrigger(EventDispatcher *parent, const std::string &name) {
    parent->add_on_text_callback([this, name](const std::string &received, const std::string &text, bool known) {
      if (received == name) this->trigger(text, known);
    });
  }
};

template<typename... Ts> class PublishAction : public Action<Ts...> {
 public:
  explicit PublishAction(EventDispatcher *parent) : parent_(parent) {}
  void set_event(const std::string &event) { event_ = event; }
  void play(const Ts &...x) override {
    parent_->publish(event_);
    this->play_next_(x...);
  }
 protected:
  EventDispatcher *parent_;
  std::string event_;
};

template<typename... Ts> class SetStateAction : public Action<Ts...> {
 public:
  explicit SetStateAction(EventDispatcher *parent) : parent_(parent) {}
  void set_name(const std::string &name) { name_ = name; }
  void set_data(State data) { data_ = data; }
  void play(const Ts &...x) override {
    parent_->set_state(name_, data_);
    this->play_next_(x...);
  }
 protected:
  EventDispatcher *parent_;
  std::string name_;
  State data_{State::UNKNOWN};
};

template<typename... Ts> class SetValueAction : public Action<Ts...> {
 public:
  explicit SetValueAction(EventDispatcher *parent) : parent_(parent) {}
  void set_name(const std::string &name) { name_ = name; }
  void set_data(float data) { data_ = data; }
  void play(const Ts &...x) override {
    parent_->set_value(name_, data_);
    this->play_next_(x...);
  }
 protected:
  EventDispatcher *parent_;
  std::string name_;
  float data_{NAN};
};

template<typename... Ts> class SetTextAction : public Action<Ts...> {
 public:
  explicit SetTextAction(EventDispatcher *parent) : parent_(parent) {}
  void set_name(const std::string &name) { name_ = name; }
  void set_data(const std::string &data) { data_ = data; }
  void play(const Ts &...x) override {
    parent_->set_text(name_, data_);
    this->play_next_(x...);
  }
 protected:
  EventDispatcher *parent_;
  std::string name_;
  std::string data_;
};

template<typename... Ts> class ClearTextAction : public Action<Ts...> {
 public:
  explicit ClearTextAction(EventDispatcher *parent) : parent_(parent) {}
  void set_name(const std::string &name) { name_ = name; }
  void play(const Ts &...x) override {
    parent_->clear_text(name_);
    this->play_next_(x...);
  }
 protected:
  EventDispatcher *parent_;
  std::string name_;
};

}  // namespace event_dispatcher
}  // namespace esphome
