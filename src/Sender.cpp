#include "Sender.hpp"

#include <iostream>

#include "json.hpp"

using json = nlohmann::json;

Sender::Sender() {}

void Sender::send(int run_id, int message_order, int bandwidth_kbps,
                  int latency_ms, std::string message_body) {
    json message = {{"body", message_body},
                    {"msgtype", "m.text"},
                    {"runId", run_id},
                    {"messageOrder", message_order},
                    // {"senderTimeTs", sender_time_ts},
                    {"bandwidthKbps", bandwidth_kbps},
                    {"latencyMs", latency_ms},
                    {"protocol", "CoAP+CBOR"}};

    this->client.send(message);
}
