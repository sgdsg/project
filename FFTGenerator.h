#pragma once
#include "ComponentInterface.h"
#include "QueueData.h"
#include "SignalConfig.h"
#include "SignalManager.h"
#include <array>
#include <atomic>
#include <boost/lockfree/queue.hpp>
#include <cstdint>
#include <drogon/WebSocketConnection.h>
#include <iostream>
#include <thread>
#include <vector>
using namespace drogon;
using namespace std::chrono_literals;

class FFTGenerator : public ComponentInterface {
public:
  void toDoInThread() override;

private:
  QueueData fft_generate();
  QueueData fft_result;
};
