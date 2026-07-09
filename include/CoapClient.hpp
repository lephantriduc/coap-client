#pragma once

#include <coap3/coap.h>

#include "json.hpp"
#include <cstdint>
#include <string>

using json = nlohmann::json;

namespace ServerConfig {
const int AdressFamily = AF_INET;
const std::string IpAdrress = "134.185.90.121";
const std::uint16_t Port = 5683;
// Path to the OSCORE configuration file (resolved relative to cwd at runtime)
const std::string OscoreConfFile = "oscore.conf";
// Path to persist the sender sequence number across restarts
const std::string OscoreSeqFile  = "oscore_seq.txt";
}  // namespace ServerConfig

class CoapClient {
    coap_address_t server_address;

    coap_context_t* context;
    coap_session_t* session;

    bool response_received = false;
    const char* URI_PATH = "matrix";

    // Raw content of oscore.conf kept alive for the lifetime of the session
    std::string conf_mem;

    // Loads oscore.conf, parses it, and returns a ready-to-use oscore_conf_t.
    // Returns nullptr on any error.
    coap_oscore_conf_t* load_oscore_conf();

    // Callback invoked by libcoap to persist the sender sequence number.
    static int oscore_save_seq_num(uint64_t sender_seq_num, void* param);

   public:
    CoapClient();

    static coap_response_t response_handler(coap_session_t* session,
                                            const coap_pdu_t* sent,
                                            const coap_pdu_t* received,
                                            const coap_mid_t mid);

    void send(json message);
};
