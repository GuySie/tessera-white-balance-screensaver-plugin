"""Room tint: the ESPHome side. smart_display.register_plugin() reads the rest from the manifest and translations/."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor, smart_display
from esphome.const import (
    CONF_ID,
    DEVICE_CLASS_DURATION,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    UNIT_KELVIN,
    UNIT_MILLISECOND,
)

DEPENDENCIES = ["smart_display"]

# The part "Measure redraw" (parts/measure.yaml).
CONF_MEASURE = "measure"
CONF_PLAIN_TIME = "plain_time"
CONF_TINTED_TIME = "tinted_time"
CONF_PLAIN_PSRAM = "plain_psram"
CONF_TINTED_PSRAM = "tinted_psram"

# The part "Follow the room's light" (parts/follow.yaml).
CONF_FOLLOW = "follow"

# The board, which says what camera sensor the screen has: the SC202CS sees colours its own way (room_colour.h).
CONF_BOARD = "board"
SC202CS_BOARDS = ("tab5", "reterminald1001")

# The part "Log the room's light" (parts/room_light.yaml).
CONF_ROOM_LIGHT = "room_light"
CONF_RED = "red"
CONF_BLUE = "blue"
CONF_PIXELS = "pixels"
CONF_TEMPERATURE = "temperature"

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

RATIO = sensor.sensor_schema(
    accuracy_decimals=3,
    state_class=STATE_CLASS_MEASUREMENT,
    entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
)
# The image processor's statistics come from esp_video, which the plugin Screen camera brings.
CAMERA = cv.requires_component("esp_video_camera")
ROOM_LIGHT = cv.All(
    CAMERA,
    cv.Schema(
        {
            cv.Required(CONF_RED): RATIO,
            cv.Required(CONF_BLUE): RATIO,
            cv.Required(CONF_PIXELS): sensor.sensor_schema(
                accuracy_decimals=0,
                state_class=STATE_CLASS_MEASUREMENT,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            cv.Required(CONF_TEMPERATURE): sensor.sensor_schema(
                unit_of_measurement=UNIT_KELVIN,
                accuracy_decimals=0,
                state_class=STATE_CLASS_MEASUREMENT,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
        }
    ),
)


def AUTO_LOAD(config):
    return ["sensor"] if config and (CONF_MEASURE in config or CONF_ROOM_LIGHT in config) else []


CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(RoomTint),
        cv.Optional(CONF_BOARD): cv.string,
        cv.Optional(CONF_MEASURE): MEASURE,
        cv.Optional(CONF_FOLLOW): cv.All(CAMERA, cv.Schema({})),
        cv.Optional(CONF_ROOM_LIGHT): ROOM_LIGHT,
    }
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
    if CONF_FOLLOW in config or CONF_ROOM_LIGHT in config:
        cg.add_define("USE_ROOM_TINT_CAMERA")
        if config.get(CONF_BOARD) in SC202CS_BOARDS:
            cg.add_define("USE_ROOM_TINT_SC202CS")
    if (light := config.get(CONF_ROOM_LIGHT)) is not None:
        cg.add_define("USE_ROOM_TINT_LIGHT")
        sensors = [await sensor.new_sensor(light[key]) for key in (CONF_RED, CONF_BLUE, CONF_PIXELS, CONF_TEMPERATURE)]
        cg.add(var.set_room_light(*sensors))
