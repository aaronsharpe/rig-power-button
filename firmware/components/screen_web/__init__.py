"""Serves the e-ink screen's last image at /screen.bmp, behind the web server's login.

Call capture() at the end of the display lambda. Needs a black/white waveshare_epaper without rotation.
"""
import esphome.codegen as cg
from esphome.components import web_server_base
from esphome.components.waveshare_epaper.display import WaveshareEPaperBase
from esphome.components.web_server_base import CONF_WEB_SERVER_BASE_ID
import esphome.config_validation as cv
from esphome.const import CONF_DISPLAY_ID, CONF_ID

DEPENDENCIES = ["web_server", "display"]

ScreenWeb = cg.esphome_ns.namespace("screen_web").class_("ScreenWeb", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(ScreenWeb),
        cv.Required(CONF_DISPLAY_ID): cv.use_id(WaveshareEPaperBase),
        cv.GenerateID(CONF_WEB_SERVER_BASE_ID): cv.use_id(web_server_base.WebServerBase),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    base = await cg.get_variable(config[CONF_WEB_SERVER_BASE_ID])
    display = await cg.get_variable(config[CONF_DISPLAY_ID])
    var = cg.new_Pvariable(config[CONF_ID], base, display)
    await cg.register_component(var, config)
