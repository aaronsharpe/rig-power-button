"""USB boot keyboard + serial port on the ESP32-S3's native USB port.

ESPHome's own tinyusb_keyboard can't share the port with usb_cdc_acm and declares no boot
protocol, which many BIOSes need. This supplies one USB descriptor that carries both.
The serial side is ESPHome's usb_cdc_acm; a line reading "hb" or "hb|..." on it is a heartbeat.
"""
import esphome.codegen as cg
from esphome.components import esp32, uart
from esphome.components.tinyusb import TinyUSB
import esphome.config_validation as cv
from esphome.const import CONF_ID

CONFLICTS_WITH = ["tinyusb_keyboard"]
DEPENDENCIES = ["tinyusb", "usb_cdc_acm"]

CONF_TINYUSB_ID = "tinyusb_id"

usb_kvm_ns = cg.esphome_ns.namespace("usb_kvm")
UsbKvm = usb_kvm_ns.class_("UsbKvm", cg.Component, uart.UARTDevice)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(UsbKvm),
            cv.GenerateID(CONF_TINYUSB_ID): cv.use_id(TinyUSB),
        }
    )
    .extend(uart.UART_DEVICE_SCHEMA)
    .extend(cv.COMPONENT_SCHEMA),
    esp32.only_on_variant(supported=[esp32.VARIANT_ESP32S3]),
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    tusb = await cg.get_variable(config[CONF_TINYUSB_ID])
    cg.add(tusb.set_full_speed_config(usb_kvm_ns.CONFIGURATION_DESCRIPTOR))
    esp32.add_idf_sdkconfig_option("CONFIG_TINYUSB_HID_COUNT", 1)
