#pragma once
#include <atomic>
#include <drogon/drogon.h>
#include <iostream>
#include <json/json.h>
#include <mutex>
#include <thread>

struct SignalDto {
  int amplitude;
  int frequency;
  int sample_rate_hz;
  int fft_rate;
  bool fft_enable;
};

class ConfigManager {
public:
  static ConfigManager &instance();

  void update(const SignalDto &dto) {
    std::lock_guard lock(mutex_);
    config = dto;
    running = true;

    LOG_INFO << "Config updated: Amplitude=" << dto.amplitude
             << " Frequency=" << dto.frequency
             << " SampleRate=" << dto.sample_rate_hz << " FftRate"
             << dto.fft_rate << " FftEnable" << dto.fft_enable;
  };

  SignalDto get() {
    std::lock_guard guard(mutex_);
    return config;
  }

  void stop() { running.store(false); }

  bool isRunning() const { return running.load(); }

private:
  SignalDto config;
  std::atomic_bool running{false};
  ConfigManager() = default;
  ConfigManager(const ConfigManager &) = delete;
  ConfigManager &operator=(ConfigManager const &) = delete;
  mutable std::mutex mutex_;
};
