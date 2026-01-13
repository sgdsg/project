#pragma once
#include "ComponentInterface.h"
#include <vector>
struct ConnectionPair {
  ComponentInterface *sender;
  ComponentInterface *receiver;
};

class ComponentRegistrator {
public:
  void connect(const ConnectionPair &pair);
  static ComponentRegistrator &instance();
  void sendToReceiver(ComponentInterface *from, const QueueData &data);
  void startAllComponents();
  void stopAllComponents();
  void disconnect(ComponentInterface* component);

private:
  std::vector<ConnectionPair> connections;
  ComponentRegistrator() = default;
  ComponentRegistrator(const ComponentRegistrator &) = delete;
  ComponentRegistrator &operator=(ComponentRegistrator const &) = delete;
};