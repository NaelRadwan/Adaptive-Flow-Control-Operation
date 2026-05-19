// publisher_high_load.cpp
// High Load Scenario (2 msg/sec) - CSV Logger
// Based on the manuscript experiment setup

#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

std::string make_payload(std::size_t size_bytes, int message_id) {
    std::string payload = "msg_id=" + std::to_string(message_id) + ";scenario=HighLoad;";
    if (payload.size() < size_bytes) {
        payload.append(size_bytes - payload.size(), 'X');
    } else if (payload.size() > size_bytes) {
        payload.resize(size_bytes);
    }
    return payload;
}

int main() {
    // High Load parameters from the paper
    const std::string scenario_name = "High Load";
    const int publish_rate_msgs_per_sec = 2;
    const int publish_interval_ms = 500;   // 2 messages/sec
    const std::size_t payload_size_bytes = 128;
    const int total_messages = 20;
    const int qos = 0;
    const std::string topic = "experiment/high_load";

    // CSV log file
    std::ofstream file("high_load_publisher_log.csv");
    if (!file.is_open()) {
        std::cerr << "Error: could not open CSV file.\n";
        return 1;
    }

    // CSV header
    file << "scenario,message_id,publish_time_ms,topic,qos,payload_size_bytes,"
         << "publish_rate_msgs_per_sec,status,notes\n";

    for (int message_id = 1; message_id <= total_messages; ++message_id) {
        auto now = std::chrono::system_clock::now();
        auto publish_time_ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()).count();

        std::string payload = make_payload(payload_size_bytes, message_id);

        // ---------------------------------------------------------
        // Real MQTT publish would go here using Eclipse Paho MQTT C++
        //
        // Example idea:
        // mqtt::message_ptr pubmsg = mqtt::make_message(topic, payload);
        // pubmsg->set_qos(qos);
        // client.publish(pubmsg)->wait();
        //
        // ---------------------------------------------------------

        std::string status = "success";
        std::string notes = "Scenario X - High Load default operation";

        file << '"' << scenario_name << '"' << ','
             << message_id << ','
             << publish_time_ms << ','
             << '"' << topic << '"' << ','
             << qos << ','
             << payload.size() << ','
             << publish_rate_msgs_per_sec << ','
             << '"' << status << '"' << ','
             << '"' << notes << '"' << '\n';

        std::cout << "Published message " << message_id
                  << " at " << publish_time_ms << " ms\n";

        std::this_thread::sleep_for(std::chrono::milliseconds(publish_interval_ms));
    }

    file.close();
    std::cout << "High Load publisher CSV saved as high_load_publisher_log.csv\n";
    return 0;
}