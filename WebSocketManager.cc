#include "WebSocketManager.h"
#include "ComponentInterface.h"
#include "ConnectionPtrWrapper.h"
#include "SignalManager.h"
#include <complex>
#include <cstdint>
#include <cstdlib>
#include <fftw3.h>
#include <memory>
#include <trantor/utils/Logger.h>
#include <vector>
#include "ComponentRegistrator.h"

void WebSocketManager::removeConnection(
    const WebSocketConnectionPtr &conn) {
      auto conn_needed=connections.find(conn);
  if (conn_needed != connections.end()){
    ComponentRegistrator::instance().disconnect(conn_needed->second.get());
    conn_needed->second->stop_thread();
    connections.erase(conn_needed);
  }
}

void WebSocketManager::handleNewConnection(const HttpRequestPtr &,
                                           const WebSocketConnectionPtr &conn) {
  LOG_INFO << "клиент подключился";
  if (connections.empty()) {
    ComponentRegistrator::instance().connect({&sin, &fft});
  }
  auto wrapper = std::make_shared<ConnectionPtrWrapper>(conn);
  connections[conn] = wrapper;
  ComponentRegistrator::instance().connect({&sin, wrapper.get()});
  ComponentRegistrator::instance().connect({&fft, wrapper.get()});
  wrapper->start();
};

void WebSocketManager::handleConnectionClosed(
    const WebSocketConnectionPtr &conn) {
      LOG_INFO << "клиент отключился";
  removeConnection(conn);
  if (connections.empty()) {
    ConfigManager::instance().stop();
    ComponentRegistrator::instance().stopAllComponents();
  }
}

void WebSocketManager::handleNewMessage(const WebSocketConnectionPtr &,
                                        std::string &&,
                                        const WebSocketMessageType &) {}