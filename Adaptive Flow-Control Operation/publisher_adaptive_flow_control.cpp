// publisher_adaptive_flow_control.cpp
// Scenario Y - Adaptive Flow-Control Operation
// Publisher-side adaptive rate control with CSV logging

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <thread>
#include <vector>

struct WindowStats {
    double avg_latency_ms;
    double success_rate_percent;
};

std::string make_payload(std::size_t size_bytes, int message_id) {
    std::string payload =
        "msg_id=" + std::to_string(message_id) + ";mode=AdaptiveFlowControl;";
    if (payload.size() < size_bytes) {
        payload.append(size_bytes - payload.size(), 'X');
    } else if (payload.size() > size_bytes) {
        payload.resize(size_bytes);
    }
    return payload;
}

WindowStats simulate_window_feedback(
    int current_rate_msgs_per_sec,
    int window_message_count,
    std::mt19937& gen)
{
    // This block simulates runtime feedback for demonstration.
    // In the real experiment, these metrics should be computed from
    // actual publisher/subscriber logs and acknowledgments.

    std::uniform_int_distribution<> low_latency(40, 120);
    std::uniform_int_distribution<> med_latency(120, 240);
    std::uniform_int_distribution<> high_latency(220, 600);

    std::bernoulli_distribution high_success(0.98);
    std::bernoulli_distribution med_success(0.93);
    std::bernoulli_distribution low_success(0.80);

    std::vector<int> latencies;
    latencies.reserve(window_message_count);

    int success_count = 0;

    for (int i = 0; i < window_message_count; ++i) {
        int latency = 0;
        bool success = false;

        if (current_rate_msgs_per_sec <= 1) {
            latency = low_latency(gen);
            success = high_success(gen);
        } else if (current_rate_msgs_per_sec == 2) {
            latency = med_latency(gen);
            success = med_success(gen);
        } else {
            latency = high_latency(gen);
            success = low_success(gen);
        }

        latencies.push_back(latency);
        if (success) {
            ++success_count;
        }
    }

    const double avg_latency =
        std::accumulate(latencies.begin(), latencies.end(), 0.0) /
        static_cast<double>(latencies.size());

    const double success_rate =
        100.0 * static_cast<double>(success_count) /
        static_cast<double>(window_message_count);

    return {avg_latency, success_rate};
}

int main() {
    // ------------------------------------------------------------
    // Scenario Y parameters from the manuscript
    // ------------------------------------------------------------
    const std::string scenario_name = "Scenario Y - Adaptive Flow-Control Operation";
    const std::string topic = "experiment/adaptive_flow_control";
    const std::size_t payload_size_bytes = 128;
    const int qos = 0;

    // Adaptive control parameters from the manuscript
    const double L_th_ms = 200.0;     // latency threshold
    const double S_th_percent = 95.0; // success rate threshold
    const int beta = 10;              // rate decrease step
    const int delta = 5;              // rate increase step
    const int lambda_min = 10;        // minimum rate bound
    const int lambda_max = 200;       // maximum rate bound

    // For a lightweight demo of the first implementation step,
    // we start from a small effective rate and simulate windows.
    int lambda_current = 10; // internal control variable
    const int total_windows = 10;
    const int window_message_count = 10; // demo version
    const int initial_publish_rate_msgs_per_sec = 1;

    std::ofstream file("adaptive_flow_control_log.csv");
    if (!file.is_open()) {
        std::cerr << "Error: could not open CSV file.\n";
        return 1;
    }

    file << "window_id,message_id,scenario,publish_time_ms,topic,qos,payload_size_bytes,"
         << "effective_publish_rate_msgs_per_sec,avg_latency_ms,success_rate_percent,"
         << "L_th_ms,S_th_percent,B_t,beta,delta,lambda_current,status,notes\n";

    std::random_device rd;
    std::mt19937 gen(rd());

    int global_message_id = 1;
    int effective_publish_rate_msgs_per_sec = initial_publish_rate_msgs_per_sec;

    for (int window_id = 1; window_id <= total_windows; ++window_id) {
        // --------------------------------------------------------
        // 1) Collect runtime metrics over the observation window
        // --------------------------------------------------------
        WindowStats stats = simulate_window_feedback(
            effective_publish_rate_msgs_per_sec,
            window_message_count,
            gen);

        // --------------------------------------------------------
        // 2) Compute backpressure indicator B(t)
        // --------------------------------------------------------
        const int B_t =
            (stats.avg_latency_ms > L_th_ms || stats.success_rate_percent < S_th_percent)
                ? 1
                : 0;

        // --------------------------------------------------------
        // 3) Update adaptive control variable lambda_current
        // --------------------------------------------------------
        if (B_t == 1) {
            lambda_current = std::max(lambda_min, lambda_current - beta);
        } else {
            lambda_current = std::min(lambda_max, lambda_current + delta);
        }

        // Map the internal lambda to a small demo publish rate
        // so the first experiment step remains easy to run.
        if (lambda_current <= 20) {
            effective_publish_rate_msgs_per_sec = 1;
        } else if (lambda_current <= 40) {
            effective_publish_rate_msgs_per_sec = 2;
        } else {
            effective_publish_rate_msgs_per_sec = 3;
        }

        const int publish_interval_ms = 1000 / effective_publish_rate_msgs_per_sec;

        // --------------------------------------------------------
        // 4) Publish messages in this window and log CSV rows
        // --------------------------------------------------------
        for (int i = 0; i < window_message_count; ++i) {
            auto now = std::chrono::system_clock::now();
            auto publish_time_ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    now.time_since_epoch()).count();

            std::string payload = make_payload(payload_size_bytes, global_message_id);

            // Real Paho MQTT publish would go here:
            //
            // mqtt::message_ptr pubmsg = mqtt::make_message(topic, payload);
            // pubmsg->set_qos(qos);
            // client.publish(pubmsg)->wait();

            const std::string status = "success";
            const std::string notes = "Adaptive publisher-side control";

            file << window_id << ','
                 << global_message_id << ','
                 << '"' << scenario_name << '"' << ','
                 << publish_time_ms << ','
                 << '"' << topic << '"' << ','
                 << qos << ','
                 << payload.size() << ','
                 << effective_publish_rate_msgs_per_sec << ','
                 << std::fixed << std::setprecision(2) << stats.avg_latency_ms << ','
                 << std::fixed << std::setprecision(2) << stats.success_rate_percent << ','
                 << L_th_ms << ','
                 << S_th_percent << ','
                 << B_t << ','
                 << beta << ','
                 << delta << ','
                 << lambda_current << ','
                 << '"' << status << '"' << ','
                 << '"' << notes << '"' << '\n';

            std::cout << "Window " << window_id
                      << " | message " << global_message_id
                      << " | rate=" << effective_publish_rate_msgs_per_sec
                      << " msg/s | avg_latency=" << stats.avg_latency_ms
                      << " | success=" << stats.success_rate_percent
                      << "% | B(t)=" << B_t << '\n';

            ++global_message_id;
            std::this_thread::sleep_for(std::chrono::milliseconds(publish_interval_ms));
        }
    }

    file.close();
    std::cout << "CSV saved as adaptive_flow_control_log.csv\n";
    return 0;
}