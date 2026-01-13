#include "DtoJson.h"
Json::Value DtoToJson(SignalDto& signal) {
    Json::Value signal_config_json;
    signal_config_json["amplitude"]=signal.amplitude;
    signal_config_json["frequency"]=signal.frequency;
    signal_config_json["sample_rate_hz"]=signal.sample_rate_hz;
    signal_config_json["fft_rate"]=signal.fft_rate;
    signal_config_json["fft_enable"]=signal.fft_enable;
    return signal_config_json;
}
SignalDto JsonToDto(Json::Value&json){
    SignalDto signal;
    signal.amplitude=json["amplitude"].asInt();
    signal.frequency=json["frequency"].asInt();
    signal.sample_rate_hz=json["sample_rate_hz"].asInt();
    signal.fft_rate=json["fft_rate"].asInt();
    signal.fft_enable=json["fft_enable"].asBool();
    return signal;
    }