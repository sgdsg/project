#include <drogon/drogon.h>
#include "ComponentInterface.h"
#include "ComponentRegistrator.h"
#include "FFTGenerator.h"
#include "SignalConfig.h"
#include "ConfigController.h"
#include "SinGenerator.h"
#include "WebSocketManager.h"
int main() {


   
    drogon::app().addListener("0.0.0.0", 1037);

    drogon::app().registerPreRoutingAdvice(
        [](const drogon::HttpRequestPtr& req,
           drogon::AdviceCallback&& callback,
           drogon::FilterChainCallback&& chain) {
            
            if (req->method() == drogon::Options) {
                auto resp = drogon::HttpResponse::newHttpResponse();
                resp->addHeader("Access-Control-Allow-Origin", "*");
                resp->addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
                resp->addHeader("Access-Control-Allow-Headers", "*");
                callback(resp);
                return;
            }

            chain(); 
        }
    );

    drogon::app().registerPostHandlingAdvice(
        [](const drogon::HttpRequestPtr& req, const drogon::HttpResponsePtr& resp) {
            resp->addHeader("Access-Control-Allow-Origin", "*");
        }
    );

    app().registerController(std::make_shared<ConfigController>());
    
    app().run();
    return 0;
}
    