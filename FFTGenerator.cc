#include "FFTGenerator.h"
#include "QueueData.h"
#include "SignalManager.h"

void FFTGenerator::toDoInThread() {
  while (stream_active) {
    if (!ConfigManager::instance().isRunning()) {
      LOG_INFO << "FFT Waiting Config...";
      std::this_thread::sleep_for(100ms);
      continue;
    }
    QueueData fft_data = fft_generate();
    if (!fft_data.data || fft_data.size == 0)
      continue;
    fft_data.metaSet(PacketType::FFT);
    sendTo(fft_data);
    // LOG_INFO << "FFT send size=" << fft_data.size;
    // LOG_INFO << "FFT SENT";
    std::this_thread::sleep_for(10ms);
  }
}

QueueData FFTGenerator::fft_generate() {
  QueueData sin_data;
  if (!readFromQueue(sin_data))
    return {};
  return SignalManager::instance().GetFftValue(sin_data);
  ;
}
