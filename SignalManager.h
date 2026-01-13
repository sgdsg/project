#pragma once
#include "QueueData.h"
#include "complex"
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fftw3.h>
#include <vector>

class SignalManager {
public:
  static SignalManager &instance();

  QueueData GetSinValue();
  QueueData GetFftValue(QueueData &time_data);

private:
  int offset = 0;
};
class FftWrapper {
public:
  void SetData(QueueData &time_data);
  bool CreateFftPlan();
  void StartFftPlan();
  void Clear();
  QueueData GetResult();
  FftWrapper();
  ~FftWrapper();

private:
  std::vector<double> fft_in;
  int FFT_PACKET_SIZE = 0;
  int current_fft_size = 0;
  int fft_rate = 0;
  int sample_rate = 0;
  std::vector<std::complex<double>> fft_out;
  fftw_plan fft_plan = nullptr;
};