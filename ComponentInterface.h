#pragma once
#include "QueueData.h"
#include <boost/lockfree/queue.hpp>
#include <memory>
#include <mutex>
#include <thread>
#include <trantor/utils/Logger.h>
#include <vector>
class ComponentRegistrator;

class ComponentInterface {

public:
  virtual ~ComponentInterface() = default;

private:
  std::thread thread;

  boost::lockfree::queue<QueueData> queue{16};

protected:

  std::atomic_bool stream_active{false};

  virtual void toDoInThread() = 0;

  void sendTo(const QueueData &data);

  bool readFromQueue(QueueData &data_out);

public:
  void receiveData(const QueueData &data);

  void start_thread();

  void stop_thread();
};