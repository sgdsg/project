#include "SignalManager.h"
#include "QueueData.h"
#include "SignalConfig.h"
#include <cstdint>

SignalManager &SignalManager::instance() {
  static SignalManager instance;
  return instance;
}

QueueData SignalManager::GetSinValue() {
  auto cfg = ConfigManager::instance().get();
  int amplitude = cfg.amplitude;
  int freq = cfg.frequency;
  int sample_rate = cfg.sample_rate_hz;
  QueueData data = QueueData::Allocate<int16_t>(sample_rate);
  auto *time_data = QueueData::cast<int16_t>(data);
  for (int i = 0; i < sample_rate; i++) {
    int index = (i + offset) % sample_rate;
    double sin_val = std::sin(
        2.0 * M_PI * freq *
        (static_cast<double>(index) / static_cast<double>(sample_rate)));
    time_data[i] = static_cast<int16_t>(amplitude * sin_val);
  }

  offset += 25;

  int16_t last_sample = time_data[sample_rate - 1];
  std::memmove(time_data, time_data + 1, (sample_rate - 1) * sizeof(int16_t));
  time_data[sample_rate - 1] = last_sample;

  return data;
}

FftWrapper::FftWrapper() {}

FftWrapper::~FftWrapper() {
  if (fft_plan != nullptr) {
    fftw_destroy_plan(fft_plan);
  }
}

void FftWrapper::SetData(QueueData &data) {
  size_t size = data.size / sizeof(int16_t);
  auto *time_data = QueueData::cast<int16_t>(data);
  fft_rate = ConfigManager::instance().get().fft_rate;
  current_fft_size = fft_rate;
  sample_rate = ConfigManager::instance().get().sample_rate_hz;
  int old_size = fft_in.size();
  FFT_PACKET_SIZE += size;
  fft_in.resize(FFT_PACKET_SIZE);
  for (int i = 0; i < size; i++) {
    fft_in[old_size + i] = static_cast<double>(time_data[i]);
  }
  if ((fft_rate - FFT_PACKET_SIZE) <= sample_rate) {
    fft_in.resize(fft_rate, 0.0);
    FFT_PACKET_SIZE = fft_rate;
  }
  data.cleanUp<uint8_t>();
}

bool FftWrapper::CreateFftPlan() {
  fft_rate = ConfigManager::instance().get().fft_rate;
  if (fft_rate <= 0) {
    return false;
  }

  if (FFT_PACKET_SIZE < fft_rate) {
    return false;
  }

  if (fft_rate != current_fft_size) {
    current_fft_size = fft_rate;
  }
  if (fft_plan) {
    fftw_destroy_plan(fft_plan);
    fft_plan = nullptr;
  }
  fft_out.resize(current_fft_size / 2 + 1);

  fft_plan = fftw_plan_dft_r2c_1d(
      current_fft_size, fft_in.data(),
      reinterpret_cast<fftw_complex *>(fft_out.data()), FFTW_ESTIMATE);

  return true;
}

void FftWrapper::StartFftPlan() { fftw_execute(fft_plan); }

void FftWrapper::Clear() {
  FFT_PACKET_SIZE = 0;
  fft_in.clear();
}

QueueData FftWrapper::GetResult() {
  QueueData fft_data = QueueData::Allocate<float>(current_fft_size / 2 + 1);
  auto *fft = QueueData::cast<float>(fft_data);
  for (int i = 0; i < current_fft_size / 2 + 1; i++) {
    float mag = std::abs(fft_out[i]);
    fft[i] = mag / current_fft_size;
  }
  return fft_data;
}

QueueData SignalManager::GetFftValue(QueueData &time_data) {
  auto cfg = ConfigManager::instance().get();
  if (cfg.fft_enable) {

    static FftWrapper fft;

    fft.SetData(time_data);

    if (fft.CreateFftPlan()) {
      fft.StartFftPlan();
      auto result = fft.GetResult();
      fft.Clear();
      return result;
    }
  }
  return {};
}
