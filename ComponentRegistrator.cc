#include "ComponentRegistrator.h"
#include "ComponentInterface.h"
#include "ConnectionPtrWrapper.h"
#include "QueueData.h"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <trantor/utils/Logger.h>
#include <typeindex>

ComponentRegistrator &ComponentRegistrator::instance() {
  static ComponentRegistrator instance;
  return instance;
}

void ComponentRegistrator::connect(const ConnectionPair &pair) {
  connections.push_back(pair);
  }

void ComponentRegistrator::disconnect(ComponentInterface* component) {
  for (size_t i=0;i<connections.size();) {
    if (connections[i].sender==component || connections[i].receiver==component) {
      connections.erase(connections.begin()+i);
      LOG_INFO << "disconnected";
    }
    else {
      i++;
    }
  }
}

void ComponentRegistrator::sendToReceiver(ComponentInterface *from,
                                          const QueueData &data) {
  int last = -1;
  for (int i = 0; i < connections.size(); i++) {
    if (connections[i].sender == from && connections[i].receiver) {
      last = i;
    }
  }
  if (last == -1) {
    LOG_ERROR << "No receiver for sender=" << from;
    return;
  }
  for (int i = 0; i < last; i++) {
    if (connections[i].sender == from && connections[i].receiver) {
      auto data_copy = QueueData::Allocate<uint8_t>(data.size);
      std::memcpy(data_copy.data, data.data, data.size);
      if (data.meta && data.meta_size == sizeof(PacketType)) {
        data_copy.metaSet((*static_cast<PacketType *>(data.meta)));
      } else {
        data_copy.meta = nullptr;
        data_copy.meta_size = 0;
      }
      connections[i].receiver->receiveData(data_copy);
    }
  }
  connections[last].receiver->receiveData(data);
}

void ComponentRegistrator::startAllComponents() {
  for (int i = 0; i < connections.size(); i++) {
    connections[i].sender->start_thread();
    connections[i].receiver->start_thread();
  }
}

void ComponentRegistrator::stopAllComponents() {
  for (int i = 0; i < connections.size(); i++) {
    connections[i].sender->stop_thread();
    connections[i].receiver->stop_thread();
  }
}