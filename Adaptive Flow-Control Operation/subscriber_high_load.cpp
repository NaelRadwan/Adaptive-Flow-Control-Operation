// subscriber_high_load.cpp
// High Load Scenario (2 msg/sec) - Subscriber CSV Logger

#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

int main() {
    const std::string scenario_name = "High Load";
    const std::string topic = "experiment/high_load";
    const int total_messages = 20;

    std::ofstream file("high_load_subscriber_log.csv");
    if (!file.is_open()) {
        std::cerr << "Error: could not open subscriber CSV file.\n";
        return 1;
    }

    file << "scenario,message_id,receive_time_ms,topic,status,notes\n";

    // Simulated receive loop
    for (int message_id = 1; message_id <= total_messages; ++message_id) {
        auto now = std::chrono::system_clock::now();
        auto receive_time_ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()).count();

        std::string status = "received";
        std::string notes = "Scenario X - High Load subscriber side";

        file << '"' << scenario_name << '"' << ','
             << message_id << ','
             << receive_time_ms << ','
             << '"' << topic << '"' << ','
             << '"' << status << '"' << ','
             << '"' << notes << '"' << '\n';

        std::cout << "Received message " << message_id
                  << " at " << receive_time_ms << " ms\n";

        // Optional small sleep to simulate processing
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    file.close();
    std::cout << "High Load subscriber CSV saved as high_load_subscriber_log.csv\n";
    return 0;
}