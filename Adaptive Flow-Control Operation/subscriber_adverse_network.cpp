// subscriber_adverse_network.cpp
// Adverse Network Conditions Scenario (3 msg/sec) - Subscriber CSV Logger

#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <thread>

int main() {
    const std::string scenario_name = "Adverse Network Conditions";
    const std::string topic = "experiment/adverse_network";
    const int total_messages = 30;

    std::ofstream file("adverse_network_subscriber_log.csv");
    if (!file.is_open()) {
        std::cerr << "Error: could not open subscriber CSV file.\n";
        return 1;
    }

    file << "scenario,message_id,receive_time_ms,topic,status,notes\n";

    std::random_device rd;
    std::mt19937 gen(rd());
    std::bernoulli_distribution receive_dist(0.92); // about 8% loss

    for (int message_id = 1; message_id <= total_messages; ++message_id) {
        const bool received = receive_dist(gen);

        if (received) {
            auto now = std::chrono::system_clock::now();
            auto receive_time_ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    now.time_since_epoch()).count();

            std::string status = "received";
            std::string notes =
                "Scenario X - adverse conditions subscriber side";

            file << '"' << scenario_name << '"' << ','
                 << message_id << ','
                 << receive_time_ms << ','
                 << '"' << topic << '"' << ','
                 << '"' << status << '"' << ','
                 << '"' << notes << '"' << '\n';

            std::cout << "Received message " << message_id
                      << " at " << receive_time_ms << " ms\n";
        } else {
            std::cout << "Message " << message_id << " was not received\n";
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(333));
    }

    file.close();
    std::cout << "Adverse network subscriber CSV saved as "
              << "adverse_network_subscriber_log.csv\n";
    return 0;
}