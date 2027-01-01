#pragma once
#include <string>

#include "esphome/components/waveshare_epaper/waveshare_epaper.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"

namespace esphome::screen_web {

class ScreenWeb : public Component, public AsyncWebHandler {
 public:
  ScreenWeb(web_server_base::WebServerBase *base, waveshare_epaper::WaveshareEPaperBase *display)
      : base_(base), display_(display) {}

  void setup() override {
    this->base_->init();
    this->base_->add_handler(this);  // this one checks the login
  }
  float get_setup_priority() const override { return setup_priority::WIFI - 1.0f; }

  // Copies the finished image. The web server runs in another task, so it must not read the live buffer.
  void capture();

  bool canHandle(AsyncWebServerRequest *request) const override;
  void handleRequest(AsyncWebServerRequest *request) override;

 protected:
  web_server_base::WebServerBase *base_;
  waveshare_epaper::WaveshareEPaperBase *display_;
  Mutex lock_;
  std::string bmp_;
};

}  // namespace esphome::screen_web
