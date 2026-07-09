#include "CoapClient.hpp"

#include <arpa/inet.h>
#include <coap3/coap.h>

#include <chrono>
#include <cstdio>
#include <fstream>
#include <format>
#include <iostream>
#include <sstream>
#include <string>

#include "json.hpp"

using json = nlohmann::json;

int CoapClient::oscore_save_seq_num(uint64_t sender_seq_num, void* /*param*/) {
    std::ofstream f(ServerConfig::OscoreSeqFile,
                    std::ios::out | std::ios::trunc);
    if (!f) {
        coap_log_warn("OSCORE: cannot write seq file %s\n",
                      ServerConfig::OscoreSeqFile.c_str());
        return 0;
    }
    f << sender_seq_num << '\n';
    return 1;
}

coap_oscore_conf_t* CoapClient::load_oscore_conf() {
    std::ifstream f(ServerConfig::OscoreConfFile);
    if (!f) {
        std::cerr << "OSCORE: cannot open " << ServerConfig::OscoreConfFile
                  << '\n';
        return nullptr;
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    conf_mem = ss.str();

    uint64_t start_seq_num = 0;
    {
        std::ifstream sf(ServerConfig::OscoreSeqFile);
        if (sf) sf >> start_seq_num;
    }

    coap_str_const_t mem{conf_mem.size(),
                         reinterpret_cast<const uint8_t*>(conf_mem.data())};

    coap_oscore_conf_t* oscore_conf = coap_new_oscore_conf(
        mem, CoapClient::oscore_save_seq_num, nullptr, start_seq_num);

    if (!oscore_conf) {
        std::cerr << "OSCORE: failed to parse " << ServerConfig::OscoreConfFile
                  << '\n';
    }
    return oscore_conf;
}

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

    coap_context_set_block_mode(this->context, COAP_BLOCK_USE_LIBCOAP);

    if (!coap_oscore_is_supported()) {
        std::cerr << "OSCORE: not supported by this libcoap build!\n";
        return;
    }

    coap_oscore_conf_t* oscore_conf = load_oscore_conf();
    if (!oscore_conf) {
        std::cerr << "OSCORE: aborting session creation.\n";
        return;
    }

    this->session = coap_new_client_session_oscore(
        context, nullptr, &server_address, COAP_PROTO_UDP, oscore_conf);

    if (!this->session) {
        std::cerr << "OSCORE: failed to create client session.\n";
        return;
    }

    coap_session_set_app_data(this->session, this);

    coap_register_response_handler(this->context, CoapClient::response_handler);
}

coap_response_t CoapClient::response_handler(coap_session_t* session,
                                             const coap_pdu_t* sent,
                                             const coap_pdu_t* received,
                                             const coap_mid_t mid) {
    void* data = coap_session_get_app_data(session);
    CoapClient* client = static_cast<CoapClient*>(data);

    coap_pdu_code_t code = coap_pdu_get_code(received);
    coap_log_debug("Got response from server: %d.%02d\n",
                   COAP_RESPONSE_CLASS(code), code & 0x1F);

    client->response_received = true;

    size_t data_len = 0;
    const uint8_t* data_ptr = nullptr;
    if (coap_get_data(received, &data_len, &data_ptr) && data_len > 0) {
        std::string payload(reinterpret_cast<const char*>(data_ptr), data_len);
        coap_log_debug("%s", std::format("Server payload: {}\n", payload).c_str());
    }


    return COAP_RESPONSE_OK;
}

void CoapClient::send(json message) {
    if (!context || !session) {
        std::cerr << "CoapClient::send() called but session is not initialised "
                     "(check that oscore.conf exists in the working directory).\n";
        return;
    }

    this->response_received = false;


    // Creating the PDU
    coap_pdu_t* pdu =
        coap_new_pdu(COAP_MESSAGE_CON, COAP_REQUEST_CODE_POST, this->session);

    uint8_t arr[4];
    coap_prng(arr, 4);
    coap_add_token(pdu, 4, arr);

    // Calculate send time
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    uint64_t sender_time_ts =
        std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    message["senderTimeTs"] = sender_time_ts;

    std::vector<uint8_t> message_cbor = json::to_cbor(message);

    coap_add_option(pdu, COAP_OPTION_URI_PATH, strlen(URI_PATH),
                    reinterpret_cast<const uint8_t*>(URI_PATH));

    const uint8_t cbor_id = 60;
    coap_add_option(pdu, COAP_OPTION_CONTENT_FORMAT, sizeof(cbor_id), &cbor_id);

    // Since uint8_t is 1 byte, message_cbor.size() == amt of bytes it takes up
    coap_add_data(pdu, message_cbor.size(), message_cbor.data());

    coap_send(session, pdu);
    coap_log_debug("Message_sent!\n");
    coap_log_debug("Waiting for the response...\n");

    while (!this->response_received) {
        coap_io_process(context, 100);
    }
}
