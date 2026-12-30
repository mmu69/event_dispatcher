#include "event_dispatcher.h"
#include "esphome/core/log.h"

namespace esphome {
namespace event_dispatcher {
static const char *const TAG = "event_dispatcher";

void EventDispatcher::publish(const std::string &event) {
  ESP_LOGD(TAG, "Event: %s", event.c_str());
  event_callbacks_.call(event);
}
void EventDispatcher::add_on_event_callback(std::function<void(const std::string &)> cb) {
  event_callbacks_.add(std::move(cb));
}
void EventDispatcher::add_on_state_callback(std::function<void(const std::string &, State)> cb) {
  state_callbacks_.add(std::move(cb));
}
void EventDispatcher::add_on_value_callback(std::function<void(const std::string &, float)> cb) {
  value_callbacks_.add(std::move(cb));
}
void EventDispatcher::add_on_text_callback(std::function<void(const std::string &, const std::string &, bool)> cb) {
  text_callbacks_.add(std::move(cb));
}

bool EventDispatcher::has_state(const std::string &name) const {
  auto it = values_.find(name);
  return it != values_.end() && it->second.has_state;
}
State EventDispatcher::get_state(const std::string &name) const {
  auto it = values_.find(name);
  return it != values_.end() && it->second.has_state ? it->second.state : State::UNKNOWN;
}
void EventDispatcher::set_state(const std::string &name, State state) {
  auto &entry = values_[name];
  if (entry.has_state && entry.state == state) return;
  entry.has_state = true;
  entry.state = state;
  state_callbacks_.call(name, state);
}
void EventDispatcher::set_state(const std::string& name, bool state) {
	this->set_state(name, state ? State::ON : State::OFF);
}

bool EventDispatcher::has_value(const std::string &name) const {
  auto it = values_.find(name);
  return it != values_.end() && it->second.has_value;
}
float EventDispatcher::get_value(const std::string &name) const {
  auto it = values_.find(name);
  return it != values_.end() && it->second.has_value ? it->second.value : NAN;
}
void EventDispatcher::set_value(const std::string &name, float value) {
  auto &entry = values_[name];
  if (entry.has_value && (entry.value == value || (std::isnan(entry.value) && std::isnan(value)))) return;
  entry.has_value = true;
  entry.value = value;
  value_callbacks_.call(name, value);
}

bool EventDispatcher::has_text(const std::string &name) const {
  auto it = values_.find(name);
  return it != values_.end() && it->second.has_text;
}
std::string EventDispatcher::get_text(const std::string &name) const {
  auto it = values_.find(name);
  return it != values_.end() && it->second.has_text ? it->second.text : std::string{};
}
void EventDispatcher::set_text(const std::string &name, const std::string &text) {
  auto &entry = values_[name];
  if (entry.has_text && entry.text == text) return;
  entry.has_text = true;
  entry.text = text;
  // Copy to protect callback argument against changes to the map during callbacks.
  const std::string snapshot = entry.text;
  text_callbacks_.call(name, snapshot, true);
}
void EventDispatcher::clear_text(const std::string &name) {
  auto it = values_.find(name);
  if (it == values_.end() || !it->second.has_text) return;
  it->second.has_text = false;
  it->second.text.clear();
  text_callbacks_.call(name, std::string{}, false);
}
}  // namespace event_dispatcher
}  // namespace esphome
