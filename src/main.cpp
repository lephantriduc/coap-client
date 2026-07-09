#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

#include "Sender.hpp"

int main() {
    coap_set_log_level(COAP_LOG_INFO);

    Sender sender;

    /*
    ****************************************************************************
    ******************* IMPORTANT: CONFIG THIS BEFORE RUN **********************
    ****************************************************************************
    */
    const int messages_count = 5;
    const int bandwidth_kbps = 0;  // 0 = no throttle :-)
    const int latency_ms = 0;
    /*
     ****************************************************************************
     ****************************************************************************
     ****************************************************************************
     */

    const int SLEEP_BETWEEN_MESSAGES_S = 3;
    const std::string run_id_file = "global_run_id.txt";

    std::ifstream inFile(run_id_file);
    int run_id;
    inFile >> run_id;
    inFile.close();

    coap_log_info("Starting to send...\n");
    for (int t = 1; t <= messages_count; ++t) {
        // std::cout << "Sending #" << t << " message...\n";
        coap_log_info(std::format("Sending #{} message...\n", t).c_str());
        sender.send(run_id, t, bandwidth_kbps, latency_ms, "Hi World.");

        std::this_thread::sleep_for(
            std::chrono::seconds(SLEEP_BETWEEN_MESSAGES_S));
    }
    coap_log_info("Done sending!\n");
    run_id++;

    std::ofstream outFile(run_id_file);
    outFile << run_id;
}
