#pragma once
#include "ComponentInterface.h"
#include "QueueData.h"
#include <cstdint>
class packetBuilder {
protected:
  QueueData packetBuild(const QueueData& data, PacketType type) {
    try {
      uint16_t len = static_cast<uint16_t>(data.size);
      QueueData ndata= QueueData::Allocate<uint8_t>(3+len);
      auto packet_data=QueueData::cast<uint8_t>(ndata);
      packet_data[0]=static_cast<uint8_t>(type);
      std::memcpy(&packet_data[1], &len, 2);
      std::memcpy(&packet_data[3], data.data, len);
      return ndata;
    } catch (std::exception) {
      LOG_INFO << " Broken Pipe Error";
      return {};
    }
  }
};