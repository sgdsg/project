#pragma once

#include "ComponentInterface.h"
#include "PacketBuild.h"
#include "QueueData.h"
#include "SignalConfig.h"
#include "SignalManager.h"
#include <array>
#include <atomic>
#include <boost/lockfree/queue.hpp>
#include <cstddef>
#include <cstdint>
#include <drogon/WebSocketConnection.h>
#include <iostream>
#include <memory>
#include <thread>
#include <vector>
using namespace drogon;
using namespace std::chrono_literals;

class SinGenerator : public ComponentInterface, public packetBuilder {
public:
  void toDoInThread() override;

private:
  QueueData sin_generate();
  QueueData sin_result;
};
