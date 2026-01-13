#include "SinGenerator.h"
#include "ComponentInterface.h"
#include "QueueData.h"
#include "SignalConfig.h"
#include "SignalManager.h"
#include <boost/lockfree/lockfree_forward.hpp>
#include <cstdint>
#include <thread>
#include <vector>

void SinGenerator::toDoInThread() {
  while (stream_active) {
    if (!ConfigManager::instance().isRunning()) {
      LOG_INFO << "Sin Waiting Config...";
      std::this_thread::sleep_for(100ms);
      continue;
    }
    QueueData sin_data = sin_generate();
    sin_data.metaSet(PacketType::Sin);
    sendTo(sin_data);
    // LOG_INFO << "SIN send size=" << sin_data.size;
    // LOG_INFO << "SIN SENT";
    std::this_thread::sleep_for(10ms);
  }
}

QueueData SinGenerator::sin_generate() {
  sin_result = SignalManager::instance().GetSinValue();
  return sin_result;
}
