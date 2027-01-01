#include "screen_web.h"

namespace esphome::screen_web {

// The image buffer is protected in ESPHome's display class.
struct Buffer : waveshare_epaper::WaveshareEPaperBase {
  static const uint8_t *of(waveshare_epaper::WaveshareEPaperBase *display) { return display->*(&Buffer::buffer_); }
};

static void put(std::string &out, uint32_t value, int bytes) {
  for (int i = 0; i < bytes; i++)
    out += static_cast<char>(value >> (8 * i));
}

void ScreenWeb::capture() {
  const uint8_t *buffer = Buffer::of(this->display_);
  if (buffer == nullptr)
    return;
  const uint32_t width = this->display_->get_width(), height = this->display_->get_height();
  const uint32_t from = (width + 7) / 8, row = (from + 3) & ~3u, header = 14 + 40 + 8;

  // 1-bit BMP, top row first. In the buffer 1 = white.
  std::string bmp;
  bmp.reserve(header + row * height);
  bmp += "BM";
  put(bmp, header + row * height, 4);
  put(bmp, 0, 4);
  put(bmp, header, 4);
  put(bmp, 40, 4);
  put(bmp, width, 4);
  put(bmp, -height, 4);
  put(bmp, 1, 2);
  put(bmp, 1, 2);
  put(bmp, 0, 4);
  put(bmp, row * height, 4);
  put(bmp, 0, 4);
  put(bmp, 0, 4);
  put(bmp, 2, 4);
  put(bmp, 0, 4);
  put(bmp, 0x000000, 4);
  put(bmp, 0xFFFFFF, 4);
  for (uint32_t y = 0; y < height; y++) {
    bmp.append(reinterpret_cast<const char *>(buffer + y * from), from);
    bmp.append(row - from, '\0');
  }
  LockGuard guard(this->lock_);
  this->bmp_ = std::move(bmp);
}

bool ScreenWeb::canHandle(AsyncWebServerRequest *request) const {
  char url[AsyncWebServerRequest::URL_BUF_SIZE];
  return request->method() == HTTP_GET && request->url_to(url) == "/screen.bmp";
}

void ScreenWeb::handleRequest(AsyncWebServerRequest *request) {
  std::string bmp;
  {
    LockGuard guard(this->lock_);
    bmp = this->bmp_;
  }
  if (bmp.empty()) {
    request->send(503);  // nothing drawn yet
    return;
  }
  auto *response = request->beginResponse(200, "image/bmp", bmp);
  response->addHeader("Cache-Control", "no-store");
  request->send(response);
}

}  // namespace esphome::screen_web
