#include "ConfigController.h"
void ConfigController::SetConfig(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback) {
  LOG_INFO << "Set config";
  auto signal_json = req->getJsonObject();
  Json::Value resp_json;
  if (signal_json) {
    SignalDto dto = JsonToDto(*signal_json);
    if (dto.sample_rate_hz == 0) {
      LOG_INFO << "Zero warning";
      resp_json["error"] = "Zero warning";
      auto resp = HttpResponse::newHttpJsonResponse(resp_json);
      resp->setStatusCode(k400BadRequest);
      callback(resp);
      return;
    }
    ConfigManager::instance().update(dto);
    LOG_INFO << "User Configuration Received";
    auto responce = HttpResponse::newHttpJsonResponse(resp_json);
    responce->setStatusCode(k200OK);
    callback(responce);
  } else {
    resp_json["error"] = "Invalid JSON";
    auto resp = HttpResponse::newHttpJsonResponse(resp_json);
    resp->setStatusCode(k400BadRequest);
    callback(resp);
    return;
  }
}
