#pragma once
#include "DtoJson.h"
#include "SignalConfig.h"
#include <drogon/HttpController.h>
using namespace drogon;
class ConfigController : public HttpController<ConfigController, false> {
public:
  METHOD_LIST_BEGIN
  ADD_METHOD_TO(ConfigController::SetConfig, "/signal", Post);
  METHOD_LIST_END
  void SetConfig(const HttpRequestPtr &req,
                 std::function<void(const HttpResponsePtr &)> &&callback);
};