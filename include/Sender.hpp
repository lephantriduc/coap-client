#pragma once

#include <string>

#include "CoapClient.hpp"

class Sender {
    CoapClient client;

   public:
    Sender();
    void send(int run_id, int message_order, int bandwidth_kbps, int latency_ms,
              std::string message_body);
};
