
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import i2c, text_sensor
from esphome.const import CONF_ID

DEPENDENCIES = ["i2c"]
AUTO_LOAD = ["text_sensor"]

isl1208_ns = cg.esphome_ns.namespace("isl1208")
ISL1208 = isl1208_ns.class_(
    "ISL1208",
    cg.PollingComponent,
    i2c.I2CDevice
)

CONF_TIME_SENSOR = "time_sensor"
CONF_DATE_SENSOR = "date_sensor"

CONFIG_SCHEMA = (
    cv.Schema({
        cv.GenerateID(): cv.declare_id(ISL1208),
        cv.Optional(CONF_TIME_SENSOR): cv.use_id(text_sensor.TextSensor),
        cv.Optional(CONF_DATE_SENSOR): cv.use_id(text_sensor.TextSensor),
    })
    .extend(cv.polling_component_schema("10s"))
    .extend(i2c.i2c_device_schema(0x6F))
)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await i2c.register_i2c_device(var, config)

    if CONF_TIME_SENSOR in config:
        sens = await cg.get_variable(config[CONF_TIME_SENSOR])
        cg.add(var.set_time_sensor(sens))

    if CONF_DATE_SENSOR in config:
        sens = await cg.get_variable(config[CONF_DATE_SENSOR])
        cg.add(var.set_date_sensor(sens))
