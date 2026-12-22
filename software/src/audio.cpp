#include "pocket.h"
#include <Arduino.h>
#include <driver/i2s.h>

namespace {
bool ready = false;
int16_t stereo[512];
}

namespace pocket {
bool audioBegin() {
  i2s_config_t config = {};
  config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
  config.sample_rate = 22050; config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  config.dma_buf_count = 4; config.dma_buf_len = 256;
  config.use_apll = false; config.tx_desc_auto_clear = true;
  i2s_pin_config_t pins = {};
  // A zeroed field would put the master clock on GPIO0, a red data line of the LCD.
  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = 1; pins.ws_io_num = 2; pins.data_out_num = 40;
  pins.data_in_num = -1;
  esp_err_t err = i2s_driver_install(I2S_NUM_0, &config, 0, nullptr);
  if (err == ESP_OK) err = i2s_set_pin(I2S_NUM_0, &pins);
  if (err != ESP_OK) {
    Serial.printf("Audio: I2S initialization failed: %s\n", esp_err_to_name(err));
    return false;
  }
  ready = true;
  return true;
}
void audioSubmit(const int16_t* data, unsigned count) {
  if (!ready || !data) return;
  while (count) {
    const unsigned n = count > 256 ? 256 : count;
    for (unsigned i = 0; i < n; ++i) stereo[2 * i] = stereo[2 * i + 1] = data[i];
    size_t written = 0;
    i2s_write(I2S_NUM_0, stereo, n * 4, &written, 0);
    data += n; count -= n;
  }
}
void audioStop() {
  if (ready) { i2s_zero_dma_buffer(I2S_NUM_0); i2s_driver_uninstall(I2S_NUM_0); ready = false; }
}
}
