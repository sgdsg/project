#pragma once
#include <json/json.h>
#include "SignalConfig.h"
Json::Value DtoToJson(SignalDto& signal);
SignalDto JsonToDto(Json::Value&json);