#include "ComponentInterface.h"
#include "ComponentRegistrator.h"
#include "ConnectionPtrWrapper.h"
#include "QueueData.h"
#include <cstdint>
#include <memory>
#include <mutex>

void ComponentInterface::sendTo(const QueueData &data) {
  ComponentRegistrator::instance().sendToReceiver(this, data);
}

bool ComponentInterface::readFromQueue(QueueData &data_out) {
  if (queue.pop(data_out)) {
    return true;
  } else {
    return false;
  }
}

void ComponentInterface::receiveData(const QueueData &data) {
  queue.push(data);
}

void ComponentInterface::start_thread() {
  if (stream_active.exchange(true) == false) {
    thread = std::thread([this]() { toDoInThread(); });
  };
}

void ComponentInterface::stop_thread() {
  stream_active = false;
  if (thread.joinable()) {
    thread.join();
  }
  // QueueData data;
  // while (readFromQueue(data)) {
  //   QueueData cleanUp(data);
  // }
}