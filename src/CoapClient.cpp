#include "CoapClient.hpp"

#include <arpa/inet.h>
#include <coap3/coap.h>

#include <chrono>
#include <iostream>
#include <string>
#include <format>

#include "json.hpp"

using json = nlohmann::json;

CoapClient::CoapClient() {
    coap_startup();

    // Creating the server address
    coap_address_init(&(this->server_address));
    server_address.addr.sin.sin_family = AF_INET;
    server_address.addr.sin.sin_port = htons(ServerConfig::Port);
    server_address.size = sizeof(server_address.addr.sin);
    int pton_return_value =
        inet_pton(ServerConfig::AdressFamily, ServerConfig::IpAdrress.c_str(),
                  &server_address.addr.sin.sin_addr.s_addr);

    if (pton_return_value == 0) {
        std::cout << "Invalid network address: " << ServerConfig::IpAdrress
                  << "\n";
        return;
    } else if (pton_return_value == -1) {
        std::cout << "Invalid address family: " << ServerConfig::AdressFamily
                  << "\n";
        return;
    }

    this->context = coap_new_context(nullptr);
    this->session =
        coap_new_client_session(context, NULL, &server_address, COAP_PROTO_UDP);

    // coap_fixed_point_t timeout_s{10, 0};
    // coap_session_set_ack_timeout(this->session, timeout_s);

    coap_session_set_app_data(this->session, this);

    coap_register_response_handler(this->context, CoapClient::response_handler);
}

coap_response_t CoapClient::response_handler(coap_session_t* session,
                                             const coap_pdu_t* sent,
                                             const coap_pdu_t* received,
                                             const coap_mid_t mid) {
    void* data = coap_session_get_app_data(session);
    CoapClient* client = static_cast<CoapClient*>(data);

    coap_log_debug("Got the response from server!\n");
    client->response_received = true;

    size_t data_len = 0;
    const uint8_t* data_ptr = nullptr;
    if (coap_get_data(received, &data_len, &data_ptr)) {
        std::string payload(reinterpret_cast<const char*>(data_ptr), data_len);
        coap_log_debug(std::format("Message read: {}\n", payload).c_str());
    } else {
        coap_log_err("Error getting message from response.\n");
        return COAP_RESPONSE_FAIL;
    }

    return COAP_RESPONSE_OK;
}

void CoapClient::send(json message) {
    this->response_received = false;

    // Creating the PDU
    coap_pdu_t* pdu =
        coap_new_pdu(COAP_MESSAGE_CON, COAP_REQUEST_CODE_POST, this->session);

    // Calculate send time
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    uint64_t sender_time_ts =
        std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    message["senderTimeTs"] = sender_time_ts;

    std::vector<uint8_t> message_cbor = json::to_cbor(message);

    const uint8_t cbor_id = 60;
    coap_add_option(pdu, COAP_OPTION_CONTENT_FORMAT, sizeof(cbor_id), &cbor_id);

    coap_add_option(pdu, COAP_OPTION_URI_PATH, strlen(URI_PATH),
                    reinterpret_cast<const uint8_t*>(URI_PATH));

    // Since uint8_t is 1 byte, message_cbor.size() == amt of bytes it takes up
    coap_add_data(pdu, message_cbor.size(), message_cbor.data());

    coap_send(session, pdu);
    coap_log_debug("Message_sent!\n");
    coap_log_debug("Waiting for the response...\n");

    while (!this->response_received) {
        coap_io_process(context, 100);
    }
}
