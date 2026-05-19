// publisher_adverse_network.cpp
// Adverse Network Conditions Scenario (3 msg/sec) - CSV Logger
// Based on the manuscript experiment setup

#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <thread>

std::string make_payload(std::size_t size_bytes, int message_id) {
    std::string payload =
        "msg_id=" + std::to_string(message_id) + ";scenario=AdverseNetwork;";
    if (payload.size() < size_bytes) {
        payload.append(size_bytes - payload.size(), 'X');
    } else if (payload.size() > size_bytes) {
        payload.resize(size_bytes);
    }
    return payload;
}

int main() {
    // Parameters derived from the manuscript
    const std::string scenario_name = "Adverse Network Conditions";
    const int publish_rate_msgs_per_sec = 3;
    const int publish_interval_ms = 333;       // approx. 3 messages/sec
    const std::size_t payload_size_bytes = 128;
    const int total_messages = 30;
    const int qos = 0;
    const std::string topic = "experiment/adverse_network";

    // Network impairment model from the manuscript
    const int min_extra_delay_ms = 100;
    const int max_extra_delay_ms = 300;
    const double packet_loss_probability = 0.08;  // within 5%–10%

    std::ofstream file("adverse_network_publisher_log.csv");
    if (!file.is_open()) {
        std::cerr << "Error: could not open CSV file.\n";
        return 1;
    }

    file << "scenario,message_id,publish_time_ms,topic,qos,payload_size_bytes,"
         << "publish_rate_msgs_per_sec,simulated_delay_ms,packet_loss,status,notes\n";

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> delay_dist(min_extra_delay_ms, max_extra_delay_ms);
    std::bernoulli_distribution loss_dist(packet_loss_probability);

    for (int message_id = 1; message_id <= total_messages; ++message_id) {
        auto now = std::chrono::system_clock::now();
        auto publish_time_ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()).count();

        std::string payload = make_payload(payload_size_bytes, message_id);

        const int simulated_delay_ms = delay_dist(gen);
        const bool packet_lost = loss_dist(gen);

        // Simulate adverse network delay
        std::this_thread::sleep_for(std::chrono::milliseconds(simulated_delay_ms));

        // ---------------------------------------------------------
        // Real MQTT publish would go here using Eclipse Paho MQTT C++
        //
        // mqtt::message_ptr pubmsg = mqtt::make_message(topic, payload);
        // pubmsg->set_qos(qos);
        // client.publish(pubmsg)->wait();
        //
        // For the experiment logger, we mark messages as "dropped"
        // if packet loss is triggered in the impairment model.
        // ---------------------------------------------------------

        std::string status = packet_lost ? "dropped" : "success";
        std::string notes =
            "Scenario X - adverse conditions with delay and packet loss";

        file << '"' << scenario_name << '"' << ','
             << message_id << ','
             << publish_time_ms << ','
             << '"' << topic << '"' << ','
             << qos << ','
             << payload.size() << ','
             << publish_rate_msgs_per_sec << ','
             << simulated_delay_ms << ','
             << (packet_lost ? 1 : 0) << ','
             << '"' << status << '"' << ','
             << '"' << notes << '"' << '\n';

        std::cout << "Message " << message_id
                  << " | delay=" << simulated_delay_ms << " ms"
                  << " | status=" << status << '\n';

        std::this_thread::sleep_for(std::chrono::milliseconds(publish_interval_ms));
    }

    file.close();
    std::cout << "Adverse network publisher CSV saved as "
              << "adverse_network_publisher_log.csv\n";
    return 0;
}