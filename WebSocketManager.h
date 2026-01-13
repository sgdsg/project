#pragma once
#include "ConnectionPtrWrapper.h"
#include <drogon/WebSocketConnection.h>
#include <drogon/WebSocketController.h>
#include <fftw3.h>
#include <memory>
#include <trantor/utils/Logger.h>
#include <unordered_map>
#include "SinGenerator.h"
#include "FFTGenerator.h"

using namespace std::chrono_literals;
using namespace drogon;

class SinGenerator;
class FFTGenerator;

class WebSocketManager : public drogon::WebSocketController<WebSocketManager> {
public:
  void handleNewMessage(const WebSocketConnectionPtr &, std::string &&,
                        const WebSocketMessageType &) override;

  void handleNewConnection(const HttpRequestPtr &,
                           const WebSocketConnectionPtr &conn) override;

  void handleConnectionClosed(const WebSocketConnectionPtr &conn) override;

  WS_PATH_LIST_BEGIN
  WS_PATH_ADD("/stream");
  WS_PATH_LIST_END

private:
  int client_id;
  SinGenerator sin;
  FFTGenerator fft;

  void removeConnection(const WebSocketConnectionPtr &conn);

  std::unordered_map<WebSocketConnectionPtr, std::shared_ptr<ConnectionPtrWrapper>> connections;
};
