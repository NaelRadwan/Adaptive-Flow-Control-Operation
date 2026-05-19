// publisher_first_step_normal_load.cpp
// Real Eclipse Paho MQTT C++ publisher
// First step of the experiment: Scenario X - Default MQTT Operation
// Normal Load = 1 message/second

#include <mqtt/async_client.h>

#include <chrono>
#include <csignal>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

namespace {
volatile std::sig_atomic_t g_stop = 0;

void signal_handler(int) {
    g_stop = 1;
}

long long now_epoch_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(
               system_clock::now().time_since_epoch())
        .count();
}

std::string make_payload(std::size_t size_bytes, int message_id, long long publish_time_ms) {
    std::ostringstream oss;
    oss << "message_id=" << message_id
        << ";publish_time_ms=" << publish_time_ms
        << ";scenario=NormalLoad;";

    std::string payload = oss.str();

    if (payload.size() < size_bytes) {
        payload.append(size_bytes - payload.size(), 'X');
    } else if (payload.size() > size_bytes) {
        payload.resize(size_bytes);
    }

    return payload;
}

std::string csv_escape(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        if (c == '"') c = '\'';
    }
    return out;
}
} // namespace

int main() {
    const std::string scenario_name = "Scenario X - Default MQTT Operation (Normal Load)";
    const std::string broker_address = "tcp://127.0.0.1:1883";
    const std::string client_id = "publisher_first_step_normal_load";
    const std::string topic = "experiment/normal_load";

    const int qos = 1;
    const bool retained = false;

    const int publish_rate_msgs_per_sec = 1;
    const int publish_interval_ms = 1000;
    const std::size_t payload_size_bytes = 128;
    const int total_messages = 20;

    const std::string csv_filename = "publisher_first_step_normal_load.csv";

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    std::ofstream csv(csv_filename);
    if (!csv.is_open()) {
        std::cerr << "Failed to open CSV file: " << csv_filename << '\n';
        return 1;
    }

    csv << "scenario,message_id,publish_time_ms,topic,qos,payload_size_bytes,"
           "publish_rate_msgs_per_sec,status,error_message\n";

    try {
        mqtt::async_client client(broker_address, client_id);

        mqtt::connect_options conn_opts;
        conn_opts.set_clean_session(true);
        conn_opts.set_automatic_reconnect(true);

        std::cout << "Connecting publisher to broker: " << broker_address << '\n';
        client.connect(conn_opts)->wait();
        std::cout << "Publisher connected.\n";

        for (int message_id = 1; message_id <= total_messages && !g_stop; ++message_id) {
            const long long publish_time_ms = now_epoch_ms();
            const std::string payload =
                make_payload(payload_size_bytes, message_id, publish_time_ms);

            std::string status = "success";
            std::string error_message;

            try {
                auto pubmsg = mqtt::make_message(topic, payload);
                pubmsg->set_qos(qos);
                pubmsg->set_retained(retained);

                client.publish(pubmsg)->wait();

                std::cout << "Published message_id=" << message_id
                          << " at " << publish_time_ms << " ms\n";
            } catch (const mqtt::exception& e) {
                status = "failed";
                error_message = e.what();

                std::cerr << "Publish failed for message_id=" << message_id
                          << ": " << e.what() << '\n';
            }

            csv << '"' << scenario_name << '"' << ','
                << message_id << ','
                << publish_time_ms << ','
                << '"' << topic << '"' << ','
                << qos << ','
                << payload.size() << ','
                << publish_rate_msgs_per_sec << ','
                << '"' << status << '"' << ','
                << '"' << csv_escape(error_message) << '"' << '\n';

            csv.flush();
            std::this_thread::sleep_for(std::chrono::milliseconds(publish_interval_ms));
        }

        client.disconnect()->wait();
        std::cout << "Publisher disconnected.\n";
    } catch (const mqtt::exception& e) {
        std::cerr << "Publisher fatal error: " << e.what() << '\n';
        return 1;
    }

    std::cout << "Publisher CSV saved to " << csv_filename << '\n';
    return 0;
}