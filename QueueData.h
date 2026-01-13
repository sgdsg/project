#pragma once

#include "stdint.h"
#include <cstddef>
#include <cstdint>
#include <cstring>

enum class PacketType : int {
  Sin,
  FFT,
};

struct QueueData {
  void *meta = nullptr;
  size_t meta_size=0;

  void *data = nullptr;
  size_t size=0;

  template<class T>
  static QueueData Allocate(size_t count) {
    QueueData data;
    data.data=new T[count];
    data.size= sizeof(T)*count;
    return data;
  }

  template <class T>
  static T* cast(const QueueData& data) {
    return static_cast<T*>(data.data);
  }

  void metaSet(PacketType type) {
    meta=new PacketType(type);
    meta_size=sizeof(PacketType);
  }

  template<class T>
  void cleanUp() {
    delete[] static_cast<T*>(this->data);
    delete static_cast<PacketType*>(this->meta);
    this->data = nullptr;
    this->size = 0;
    this->meta = nullptr;
    this->meta_size=0;
  }
};
