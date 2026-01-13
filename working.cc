#include "WebSocketManager.h"
#include <complex>
#include <cstdint>
#include <cstdlib>
#include <fftw3.h>
#include <memory>
#include <trantor/utils/Logger.h>
#include <vector>
void WebSocketManager::handleNewConnection(const HttpRequestPtr &,
                                           const WebSocketConnectionPtr &conn) {
  LOG_INFO << "клиент подключился";
  if (stream_active.exchange(true) == false) {
    stream_thread = std::thread([this, conn]() { stream(conn); });
  };
};
void WebSocketManager::handleConnectionClosed(
    const WebSocketConnectionPtr &conn) {
  ConfigManager::instance().stop();
  if (stream_thread.joinable()) {
    stream_thread.join();
  }
  stream_active = false;
}
void WebSocketManager::stream(const WebSocketConnectionPtr &conn) {
  fftw_plan fft_plan = nullptr;
  int current_fft_size = 0;
  int FFT_PACKET_SIZE = 0;
  std::vector<double> fft_in;
  std::vector<std::complex<double>> fft_out;
  while (conn->connected()) {
    if (!ConfigManager::instance().isRunning()) {
      LOG_INFO << "Waiting Config...";
      std::this_thread::sleep_for(100ms);
      continue;
    }

    auto cfg = ConfigManager::instance().get();
    int fft_rate = cfg.fft_rate;
    int freq = cfg.frequency;

    int amplitude = cfg.amplitude;
    int sample_rate = cfg.sample_rate_hz;

    static int offset = 0;
    std::vector<int16_t> time_data(sample_rate);

    for (int i = 0; i < sample_rate; i++) {
      int index = (i + offset) % sample_rate;
      double sin_val = std::sin(
          2.0 * M_PI * freq *
          (static_cast<double>(index) / static_cast<double>(sample_rate)));
      time_data[i] = static_cast<int16_t>(amplitude * sin_val);
      std::cout << "sin: " << sin_val << " time_val: " << time_data[i] << '\n';
    }
    offset += 100;
    int16_t last_sample = time_data[sample_rate - 1];
    std::memmove(time_data.data(), time_data.data() + 1,
                 (sample_rate - 1) * sizeof(int16_t));
    time_data[sample_rate - 1] = last_sample;

    packet_send(conn, time_data, 0);
    LOG_INFO << "SIN SENT";

    if (cfg.fft_enable) {
      int old_size = fft_in.size();
      FFT_PACKET_SIZE += time_data.size();
      fft_in.resize(FFT_PACKET_SIZE);
      for (int i = 0; i < time_data.size(); i++) {
        fft_in[old_size + i] = (time_data[i]);
      }
      if ((fft_rate - FFT_PACKET_SIZE) <= sample_rate) {
        fft_in.resize(fft_rate, 0.0);
      }
      current_fft_size = FFT_PACKET_SIZE;
      if (fft_rate != current_fft_size) {
        fft_out.resize(fft_rate / 2 + 1);
        if (fft_plan) {
          fftw_destroy_plan(fft_plan);
        }
        fft_plan = fftw_plan_dft_r2c_1d(
            fft_rate, fft_in.data(),
            reinterpret_cast<fftw_complex *>(fft_out.data()), FFTW_ESTIMATE);
        if (!fft_plan) {
          LOG_ERROR << "fft_plan equals nullptr";
        }
      }

      fftw_execute(fft_plan);

      std::vector<int16_t> fft_data(fft_rate / 2 + 1, 0);
      for (int i = 0; i < fft_rate / 2 + 1; i++) {
        float mag = std::abs(fft_out[i]);
        fft_data[i] = mag / fft_rate;
      }
      packet_send(conn, fft_data, 1);
      FFT_PACKET_SIZE = 0;
      LOG_INFO << "FFT SENT";
      fft_in.clear();
    }

    std::this_thread::sleep_for(std::chrono::microseconds(
        static_cast<std::chrono::microseconds::rep>(1000000)));
  }
  if (fft_plan)
    fftw_destroy_plan(fft_plan);
}

void WebSocketManager::handleNewMessage(const WebSocketConnectionPtr &,
                                        std::string &&,
                                        const WebSocketMessageType &) {}