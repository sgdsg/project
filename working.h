#pragma once
#include "DtoJson.h"
#include "SignalConfig.h"
#include <chrono>
#include <cmath>
#include <drogon/WebSocketConnection.h>
#include <drogon/WebSocketController.h>
#include <fftw3.h>
using namespace std::chrono_literals;
using namespace drogon;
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
  void stream(const WebSocketConnectionPtr &conn);
  std::thread stream_thread;
  std::atomic_bool stream_active{false};
  void packet_send(const WebSocketConnectionPtr &conn,
                   std::vector<int16_t> &data, int type) {
    uint16_t len = data.size() * sizeof(int16_t);
    std::vector<char> packet(3 + len);
    packet[0] = type;
    std::memcpy(&packet[1], &len, 2);
    std::memcpy(&packet[3], data.data(), len);
    conn->send(reinterpret_cast<char *>(packet.data()), packet.size(),
               WebSocketMessageType::Binary);
  }
};