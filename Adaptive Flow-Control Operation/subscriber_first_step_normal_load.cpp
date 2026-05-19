// subscriber_first_step_normal_load.cpp
// Real Eclipse Paho MQTT C++ subscriber
// First step of the experiment: Scenario X - Default MQTT Operation
// Normal Load = 1 message/second

#include <mqtt/async_client.h>

#include <chrono>
#include <csignal>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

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

std::map<std::string, std::string> parse_payload(const std::string& payload) {
    std::map<std::string, std::string> result;
    std::stringstream ss(payload);
    std::string token;

    while (std::getline(ss, token, ';')) {
        auto pos = token.find('=');
        if (pos != std::string::npos) {
            result[token.substr(0, pos)] = token.substr(pos + 1);
        }
    }
    return result;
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
    const std::string client_id = "subscriber_first_step_normal_load";
    const std::string topic = "experiment/normal_load";

    const int qos = 1;
    const int expected_messages = 20;
    const std::string csv_filename = "subscriber_first_step_normal_load.csv";

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    std::ofstream csv(csv_filename);
    if (!csv.is_open()) {
        std::cerr << "Failed to open CSV file: " << csv_filename << '\n';
        return 1;
    }

    csv << "scenario,message_id,publish_time_ms,receive_time_ms,latency_ms,"
           "topic,status,error_message\n";

    try {
        mqtt::async_client client(broker_address, client_id);

        mqtt::connect_options conn_opts;
        conn_opts.set_clean_session(true);
        conn_opts.set_automatic_reconnect(true);

        std::cout << "Connecting subscriber to broker: " << broker_address << '\n';
        client.connect(conn_opts)->wait();
        client.start_consuming();
        client.subscribe(topic, qos)->wait();

        std::cout << "Subscriber connected and subscribed to " << topic << '\n';

        int received_count = 0;

        while (!g_stop && received_count < expected_messages) {
            auto msg = client.consume_message_for(std::chrono::seconds(5));

            if (!msg) {
                std::cerr << "No message received within timeout.\n";
                continue;
            }

            const long long receive_time_ms = now_epoch_ms();
            const std::string payload = msg->to_string();

            int message_id = -1;
            long long publish_time_ms = -1;
            long long latency_ms = -1;
            std::string status = "received";
            std::string error_message;

            try {
                const auto fields = parse_payload(payload);

                if (fields.count("message_id")) {
                    message_id = std::stoi(fields.at("message_id"));
                }
                if (fields.count("publish_time_ms")) {
                    publish_time_ms = std::stoll(fields.at("publish_time_ms"));
                }
                if (publish_time_ms >= 0) {
                    latency_ms = receive_time_ms - publish_time_ms;
                }
            } catch (const std::exception& e) {
                status = "parse_error";
                error_message = e.what();
            }

            csv << '"' << scenario_name << '"' << ','
                << message_id << ','
                << publish_time_ms << ','
                << receive_time_ms << ','
                << latency_ms << ','
                << '"' << topic << '"' << ','
                << '"' << status << '"' << ','
                << '"' << csv_escape(error_message) << '"' << '\n';

            csv.flush();

            std::cout << "Received message_id=" << message_id
                      << " | latency_ms=" << latency_ms << '\n';

            ++received_count;
        }

        client.unsubscribe(topic)->wait();
        client.stop_consuming();
        client.disconnect()->wait();

        std::cout << "Subscriber disconnected.\n";
    } catch (const mqtt::exception& e) {
        std::cerr << "Subscriber fatal error: " << e.what() << '\n';
        return 1;
    }

    std::cout << "Subscriber CSV saved to " << csv_filename << '\n';
    return 0;
}