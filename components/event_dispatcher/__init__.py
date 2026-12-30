import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.const import CONF_ID

DOMAIN = "event_dispatcher"
CONF_EVENT = "event"
CONF_STATE = "state"
CONF_VALUE = "value"
CONF_TEXT = "text"
CONF_DATA = "data"
CONF_ON_EVENT = "on_event"
CONF_ON_STATE = "on_state"
CONF_ON_VALUE = "on_value"
CONF_ON_TEXT = "on_text"

ns = cg.esphome_ns.namespace(DOMAIN)
EventDispatcher = ns.class_("EventDispatcher", cg.Component)
State = ns.enum("State")
EventTrigger = ns.class_("EventTrigger", automation.Trigger.template())
StateTrigger = ns.class_("StateTrigger", automation.Trigger.template(State))
ValueTrigger = ns.class_("ValueTrigger", automation.Trigger.template(cg.float_))
TextTrigger = ns.class_("TextTrigger", automation.Trigger.template(cg.std_string, cg.bool_))
PublishAction = ns.class_("PublishAction", automation.Action)
SetStateAction = ns.class_("SetStateAction", automation.Action)
SetValueAction = ns.class_("SetValueAction", automation.Action)
SetTextAction = ns.class_("SetTextAction", automation.Action)
ClearTextAction = ns.class_("ClearTextAction", automation.Action)

STATE_VALUES = {
    "unknown": State.UNKNOWN,
    "off": State.OFF,
    "on": State.ON,
}

def validate_state(value):
    if value is True:
        return "on"
    if value is False:
        return "off"
    if isinstance(value, str) and value.lower() in STATE_VALUES:
        return value.lower()
    raise cv.Invalid("State must be true, false, on, off or unknown")

def validate_float(value):
    if isinstance(value, str) and value.lower() == "nan":
        return "nan"
    return cv.float_(value)

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(EventDispatcher),
    cv.Optional(CONF_ON_EVENT): automation.validate_automation({
        cv.GenerateID(): cv.declare_id(EventTrigger),
        cv.Required(CONF_EVENT): cv.string_strict,
    }),
    cv.Optional(CONF_ON_STATE): automation.validate_automation({
        cv.GenerateID(): cv.declare_id(StateTrigger),
        cv.Required(CONF_STATE): cv.string_strict,
    }),
    cv.Optional(CONF_ON_VALUE): automation.validate_automation({
        cv.GenerateID(): cv.declare_id(ValueTrigger),
        cv.Required(CONF_VALUE): cv.string_strict,
    }),
    cv.Optional(CONF_ON_TEXT): automation.validate_automation({
        cv.GenerateID(): cv.declare_id(TextTrigger),
        cv.Required(CONF_TEXT): cv.string_strict,
    }),
}).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    triggers = (
        (CONF_ON_EVENT, CONF_EVENT, []),
        (CONF_ON_STATE, CONF_STATE, [(State, "state")]),
        (CONF_ON_VALUE, CONF_VALUE, [(cg.float_, "value")]),
        (CONF_ON_TEXT, CONF_TEXT, [(cg.std_string, "text"), (cg.bool_, "known")]),
    )
    for section, name_key, args in triggers:
        for entry in config.get(section, []):
            trigger = cg.new_Pvariable(entry[CONF_ID], var, entry[name_key])
            await automation.build_automation(trigger, args, entry)

@automation.register_action(
    "event_dispatcher.publish", PublishAction,
    cv.Schema({
        cv.GenerateID(): cv.use_id(EventDispatcher),
        cv.Required(CONF_EVENT): cv.string_strict,
    }), synchronous=True,
)
async def publish_to_code(config, action_id, template_arg, args):
    parent = await cg.get_variable(config[CONF_ID])
    var = cg.new_Pvariable(action_id, template_arg, parent)
    cg.add(var.set_event(config[CONF_EVENT]))
    return var

@automation.register_action(
    "event_dispatcher.set_state", SetStateAction,
    cv.Schema({
        cv.GenerateID(): cv.use_id(EventDispatcher),
        cv.Required(CONF_STATE): cv.string_strict,
        cv.Required(CONF_VALUE): validate_state,
    }), synchronous=True,
)
async def set_state_to_code(config, action_id, template_arg, args):
    parent = await cg.get_variable(config[CONF_ID])
    var = cg.new_Pvariable(action_id, template_arg, parent)
    cg.add(var.set_name(config[CONF_STATE]))
    state = config[CONF_VALUE].upper()
    cg.add(var.set_data(cg.RawExpression(
        f"esphome::event_dispatcher::State::{state}"
    )))
    return var

@automation.register_action(
    "event_dispatcher.set_value", SetValueAction,
    cv.Schema({
        cv.GenerateID(): cv.use_id(EventDispatcher),
        cv.Required(CONF_VALUE): cv.string_strict,
        cv.Required(CONF_DATA): validate_float,
    }), synchronous=True,
)
async def set_value_to_code(config, action_id, template_arg, args):
    parent = await cg.get_variable(config[CONF_ID])
    var = cg.new_Pvariable(action_id, template_arg, parent)
    cg.add(var.set_name(config[CONF_VALUE]))
    data = cg.RawExpression("NAN") if config[CONF_DATA] == "nan" else config[CONF_DATA]
    cg.add(var.set_data(data))
    return var

@automation.register_action(
    "event_dispatcher.set_text", SetTextAction,
    cv.Schema({
        cv.GenerateID(): cv.use_id(EventDispatcher),
        cv.Required(CONF_TEXT): cv.string_strict,
        cv.Required(CONF_DATA): cv.string,
    }), synchronous=True,
)
async def set_text_to_code(config, action_id, template_arg, args):
    parent = await cg.get_variable(config[CONF_ID])
    var = cg.new_Pvariable(action_id, template_arg, parent)
    cg.add(var.set_name(config[CONF_TEXT]))
    cg.add(var.set_data(config[CONF_DATA]))
    return var

@automation.register_action(
    "event_dispatcher.clear_text", ClearTextAction,
    cv.Schema({
        cv.GenerateID(): cv.use_id(EventDispatcher),
        cv.Required(CONF_TEXT): cv.string_strict,
    }), synchronous=True,
)
async def clear_text_to_code(config, action_id, template_arg, args):
    parent = await cg.get_variable(config[CONF_ID])
    var = cg.new_Pvariable(action_id, template_arg, parent)
    cg.add(var.set_name(config[CONF_TEXT]))
    return var
