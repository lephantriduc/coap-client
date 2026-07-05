#include <filesystem>
#include <fstream>
#include <iostream>

#include "Sender.hpp"

int main() {
    Sender sender;

    const int bandwidth_kbps = 32;  // 0 = no throttle :-)
    const int latency_ms = 0;
    const int iterations = 10;
    const std::string run_id_file = "run_id.txt";

    std::ifstream inFile(run_id_file);
    int run_id;
    inFile >> run_id;
    inFile.close();

    std::cout << "Starting to send...\n";
    for (int t = 1; t <= iterations; ++t) {
        std::cout << "Sending #" << t << " message...\n";
        sender.send(run_id, t, bandwidth_kbps, latency_ms, "Hi World.");
    }
    run_id++;
    
    std::ofstream outFile(run_id_file);
    outFile << run_id;
}
