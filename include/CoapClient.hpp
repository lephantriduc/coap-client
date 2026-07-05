#pragma once

#include <coap3/coap.h>

#include "json.hpp"
#include <string>

using json = nlohmann::json;

namespace ServerConfig {
const int AdressFamily = AF_INET;
const std::string IpAdrress = "134.185.90.121";
const std::uint16_t Port = 5683;
}  // namespace ServerConfig

class CoapClient {
    coap_address_t server_address;

    coap_context_t* context;
    coap_session_t* session;

    bool response_received = false;
    const char* URI_PATH = "matrix";
    // std::string BANDWIDTH_KBPS;
    // std::string LATENCY_MS;

   public:
   CoapClient();
    static coap_response_t response_handler(coap_session_t* session,
                                           const coap_pdu_t* sent,
                                           const coap_pdu_t* received,
                                           const coap_mid_t mid);


    void send(json message);
};
