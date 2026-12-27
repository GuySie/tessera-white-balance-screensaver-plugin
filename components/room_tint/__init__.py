"""Room tint: the ESPHome side. smart_display.register_plugin() reads the rest from the manifest and translations/."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor, smart_display
from esphome.const import (
    CONF_ID,
    DEVICE_CLASS_DURATION,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    UNIT_MILLISECOND,
)

DEPENDENCIES = ["smart_display"]

# The part "Measure redraw" (parts/measure.yaml).
CONF_MEASURE = "measure"
CONF_PLAIN_TIME = "plain_time"
CONF_TINTED_TIME = "tinted_time"
CONF_PLAIN_PSRAM = "plain_psram"
CONF_TINTED_PSRAM = "tinted_psram"

room_tint_ns = cg.esphome_ns.namespace("room_tint")
RoomTint = room_tint_ns.class_("RoomTint", cg.Component)

TIME = sensor.sensor_schema(
    unit_of_measurement=UNIT_MILLISECOND,
    accuracy_decimals=1,
    device_class=DEVICE_CLASS_DURATION,
    state_class=STATE_CLASS_MEASUREMENT,
    entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
)
PSRAM = sensor.sensor_schema(
    unit_of_measurement="KB",
    accuracy_decimals=1,
    state_class=STATE_CLASS_MEASUREMENT,
    entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
)
MEASURE = cv.All(
    cv.only_on_esp32,
    cv.Schema(
        {
            cv.Required(CONF_PLAIN_TIME): TIME,
            cv.Required(CONF_TINTED_TIME): TIME,
            cv.Required(CONF_PLAIN_PSRAM): PSRAM,
            cv.Required(CONF_TINTED_PSRAM): PSRAM,
        }
    ),
)


def AUTO_LOAD(config):
    return ["sensor"] if config and CONF_MEASURE in config else []


CONFIG_SCHEMA = cv.Schema(
    {cv.GenerateID(): cv.declare_id(RoomTint), cv.Optional(CONF_MEASURE): MEASURE}
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    if (measure := config.get(CONF_MEASURE)) is not None:
        cg.add_define("USE_ROOM_TINT_MEASURE")
        for setter, time, psram in (
            (var.set_plain, CONF_PLAIN_TIME, CONF_PLAIN_PSRAM),
            (var.set_tinted, CONF_TINTED_TIME, CONF_TINTED_PSRAM),
        ):
            cg.add(setter(await sensor.new_sensor(measure[time]), await sensor.new_sensor(measure[psram])))
