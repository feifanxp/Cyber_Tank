#pragma once
#include <driver/i2s_std.h>

class VoxKnock {
 public:
  enum class Action { None, Feed, Background };

 private:
  static constexpr int gapWindows = 50;  // 500 ms between confirmed knocks
  int count = 0, remaining = 0;
  i2s_chan_handle_t rx = nullptr;
  float floorLevel = 12;
  int warm = 100, hold = 0, age = 0, crest = 0, quiet = 0;

  // One 10 ms window. Require a sudden rise followed by a short decay.
  bool detect(int level) {
    if (warm) {
      --warm;
      floorLevel += (level - floorLevel) * 0.08f;
      return false;
    }
    if (age) {
      ++age;
      if (level > crest) crest = level;
      quiet = level < crest / 4 + floorLevel ? quiet + 1 : 0;
      if (age >= 9) {
        age = 0;
        hold = quiet >= 3 ? 5 : 25;
        return quiet >= 3;
      }
      return false;
    }
    if (hold) --hold;
    if (!hold && level > 260 && level > 7 * floorLevel) {
      age = 1;
      crest = level;
      quiet = 0;
    } else {
      floorLevel += (level - floorLevel) * 0.025f;
    }
    return false;
  }

 public:
  bool begin() {
    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan.dma_frame_num = 160;
    chan.dma_desc_num = 12;
    if (i2s_new_channel(&chan, nullptr, &rx) != ESP_OK) return false;
    i2s_std_config_t cfg = {};
    cfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000);
    cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO);
    cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    cfg.gpio_cfg.bclk = GPIO_NUM_5;
    cfg.gpio_cfg.ws = GPIO_NUM_2;
    cfg.gpio_cfg.din = GPIO_NUM_4;
    cfg.gpio_cfg.dout = I2S_GPIO_UNUSED;
    if (i2s_channel_init_std_mode(rx, &cfg) == ESP_OK && i2s_channel_enable(rx) == ESP_OK) return true;
    i2s_del_channel(rx);
    rx = nullptr;
    return false;
  }

  Action poll(bool buttonDown) {
    if (!rx) return Action::None;
    static int32_t pcm[160][2];
    if (buttonDown) { count = remaining = age = 0; hold = 40; }
    for (int n = 0; n < 12; ++n) {
      size_t bytes = 0;
      if (i2s_channel_read(rx, pcm, sizeof(pcm), &bytes, 0) != ESP_OK || bytes != sizeof(pcm)) break;
      int level = 0;
      for (int ch = 0; ch < 2; ++ch) {
        int lo = 32767, hi = -32768;
        for (auto &sample : pcm) {
          int v = sample[ch] >> 16;
          if (v < lo) lo = v;
          if (v > hi) hi = v;
        }
        if (hi - lo > level) level = hi - lo;
      }
      if (detect(level)) {
        remaining = gapWindows;
        if (++count == 5) return Action::Background;
        // Ignore extra knocks until the group ends.
        if (count > 5) count = 5;
      } else if (remaining && --remaining == 0) {
        // A double knock may still be the start of a five-knock group.
        bool feed = count == 2;
        count = 0;
        if (feed) return Action::Feed;
      }
    }
    return Action::None;
  }
};
