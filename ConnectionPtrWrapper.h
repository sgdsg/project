#pragma once
#include "ComponentInterface.h"
#include <drogon/WebSocketConnection.h>
#include <memory>
class ComponentRegistrator;
using namespace drogon;
class ConnectionPtrWrapper : public ComponentInterface {
public:
  ConnectionPtrWrapper(const WebSocketConnectionPtr &conn) { ws_ptr = conn; }
  ConnectionPtrWrapper getConnPtr();
  void start();
  void stop();
  void send(const char *data, uint64_t len, const WebSocketMessageType type = WebSocketMessageType::Binary);
  void toDoInThread() override;

private:
  WebSocketConnectionPtr ws_ptr;
};