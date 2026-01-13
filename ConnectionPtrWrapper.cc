#include "ConnectionPtrWrapper.h"
#include "ComponentRegistrator.h"
#include "QueueData.h"
#include <cstdint>

void ConnectionPtrWrapper::start() {
  start_thread();
  ComponentRegistrator::instance().startAllComponents();
}
void ConnectionPtrWrapper::stop() {
  stop_thread();
  ComponentRegistrator::instance().stopAllComponents();
}

void ConnectionPtrWrapper::toDoInThread() {
  while (stream_active) {
    QueueData data;
    if (!readFromQueue(data))
      continue;

    uint16_t meta_size = data.meta_size;
    send(reinterpret_cast<const char *>(&meta_size), sizeof(meta_size));
    if (meta_size > 0) {
      send(static_cast<const char *>(data.meta), data.meta_size);
    }

    uint16_t data_size = data.size;
    send(reinterpret_cast<const char *>(&data_size), sizeof(data_size));
    if (data_size > 0) {
      send(static_cast<const char *>(data.data), data.size);
    }
  }
}

void ConnectionPtrWrapper::send(const char *data, std::size_t len,
                                const WebSocketMessageType type) {
  if (!ws_ptr || !ws_ptr->connected()) {
    return;
  }
  ws_ptr->send(data, len, type);
}