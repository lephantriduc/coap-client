#include <arpa/inet.h>
#include <coap3/coap.h>

#include <iostream>
#include <string>

namespace ServerConfig {
const int AdressFamily = AF_INET;
const std::string IpAdrress = "134.185.90.121";
const std::string Uri = "matrix";
const std::uint16_t Port = 5683;
}  // namespace ServerConfig

const char* URI_PATH = "matrix";

bool response_received = false;

coap_response_t handle_response(coap_session_t* session, const coap_pdu_t* sent,
                                const coap_pdu_t* received,
                                const coap_mid_t mid) {
    std::cout << "Got the response from server!" << "\n";
    response_received = true;
    size_t data_len = 0;
    const uint8_t* data_ptr = nullptr;
    if (coap_get_data(received, &data_len, &data_ptr)) {
        std::string payload(reinterpret_cast<const char*>(data_ptr), data_len);
        std::cout << "Message read: " << payload << "\n";
    } else {
        std::cout << "Error getting message from response." << "\n";
        return COAP_RESPONSE_FAIL;
    }

    return COAP_RESPONSE_OK;
}

int main() {
    coap_startup();

    // Creating the server address
    coap_address_t server_address;
    coap_address_init(&server_address);
    server_address.addr.sin.sin_family = AF_INET;
    server_address.addr.sin.sin_port = htons(ServerConfig::Port);
    server_address.size = sizeof(server_address.addr.sin);
    int pton_return_value =
        inet_pton(ServerConfig::AdressFamily, ServerConfig::IpAdrress.c_str(),
                  &server_address.addr.sin.sin_addr.s_addr);

    if (pton_return_value == 0) {
        std::cout << "Invalid network address: " << ServerConfig::IpAdrress
                  << "\n";
        return 1;
    } else if (pton_return_value == -1) {
        std::cout << "Invalid address family: " << ServerConfig::AdressFamily
                  << "\n";
        return 1;
    }

    coap_context_t* context = coap_new_context(nullptr);
    coap_session_t* session =
        coap_new_client_session(context, NULL, &server_address, COAP_PROTO_UDP);

    if (!session) {
        std::cout << "Session created unsuccessfully." << "\n";
        return 1;
    } else {
        std::cout << "Session created successfully." << "\n";
    }

    // Creating the PDU
    coap_pdu_t* pdu =
        coap_new_pdu(COAP_MESSAGE_CON, COAP_REQUEST_CODE_POST, session);

    coap_add_option(pdu, COAP_OPTION_URI_PATH, strlen(URI_PATH),
                    reinterpret_cast<const uint8_t*>(URI_PATH));

    const char* payload = "Hello World!";
    coap_add_data(pdu, strlen(payload),
                  reinterpret_cast<const uint8_t*>(payload));

    std::cout << "Created PDU." << "\n";

    // Registering the response handler
    coap_register_response_handler(context, handle_response);

    coap_send(session, pdu);
    std::cout << "Message sent!" << "\n";
    std::cout << "Waiting for the response..." << "\n";

    while (!response_received) {
        coap_io_process(context, 100);
    }
}
