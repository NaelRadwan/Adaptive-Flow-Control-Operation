#include <chrono>
#include <csignal>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

// ------------------------------------------------------------
// Normal Load scenario logger for MQTT experiment
// Based on the paper's first-step setup:
// - 1 publisher
// - 1 subscriber
// - fixed 128-byte payload
// - 1 message per second
// - CSV logging of timestamps, IDs, delay, and status
// ------------------------------------------------------------

namespace {
volatile std::sig_atomic_t g_stop = 0;

void signal_handler(int) {
    g_stop = 1;
}

std::string now_iso8601_utc() {
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto t = system_clock::to_time_t(now);
    const auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::tm tm_utc{};
#if defined(_WIN32)
    gmtime_s(&tm_utc, &t);
#else
    gmtime_r(&t, &tm_utc);
#endif

    std::ostringstream oss;
    oss << std::put_time(&tm_utc, "%Y-%m-%dT%H:%M:%S")
        << '.' << std::setw(3) << std::setfill('0') << ms.count() << 'Z';
    return oss.str();
}

long long now_epoch_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(
               system_clock::now().time_since_epoch())
        .count();
}

std::string make_fixed_payload(std::size_t size_bytes, int msg_id) {
    // Build a deterministic payload and pad/truncate to exactly size_bytes.
    std::string base = "msg_id=" + std::to_string(msg_id) + ";scenario=NormalLoad;";
    if (base.size() < size_bytes) {
        base.append(size_bytes - base.size(), 'X');
    } else if (base.size() > size_bytes) {
        base.resize(size_bytes);
    }
    return base;
}
} // namespace

int main() {
    // ---------- Experiment parameters from the manuscript ----------
    const std::string scenario_name = "Normal Load";
    const int publish_rate_msgs_per_sec = 1;        // 1 msg/s
    const int publish_interval_ms = 1000;           // 1 second
    const std::size_t payload_size_bytes = 128;     // fixed payload size
    const int duration_seconds = 60;                // example run: 60 s
    const int qos = 0;                              // QoS 0 or 1 in paper; use 0 here
    const std::string broker_host = "127.0.0.1";
    const int broker_port = 1883;
    const std::string topic = "experiment/normal_load";
    const std::string csv_filename = "normal_load_publisher_log.csv";

    // In your real MQTT program, these would come from actual publish results.
    // Here we simulate successful delivery under normal load.
    const std::string default_status = "success";

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    std::ofstream csv(csv_filename, std::ios::out);
    if (!csv.is_open()) {
        std::cerr << "Failed to create CSV file: " << csv_filename << '\n';
        return 1;
    }

    // ---------- CSV header ----------
    csv << "scenario,message_id,publish_time_iso,publish_epoch_ms,"
        << "topic,qos,payload_size_bytes,publish_rate_msgs_per_sec,"
        << "broker_host,broker_port,status,notes\n";

    std::cout << "Starting Normal Load experiment...\n";
    std::cout << "CSV output: " << csv_filename << '\n';

    const auto experiment_start = std::chrono::steady_clock::now();

    int message_id = 1;
    while (!g_stop) {
        const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                                 std::chrono::steady_clock::now() - experiment_start)
                                 .count();
        if (elapsed >= duration_seconds) {
            break;
        }

        // ---------- Simulate publish event ----------
        const std::string payload = make_fixed_payload(payload_size_bytes, message_id);
        const std::string publish_time_iso = now_iso8601_utc();
        const long long publish_epoch = now_epoch_ms();

        // In the real implementation, this is where you would call the MQTT publish API:
        //
        //   mqtt::message_ptr pubmsg = mqtt::make_message(topic, payload);
        //   pubmsg->set_qos(qos);
        //   client.publish(pubmsg)->wait();
        //
        // Then write actual success/failure to the CSV.

        const std::string status = default_status;
        const std::string notes = "Scenario X - default MQTT operation";

        // ---------- Write CSV row ----------
        csv << '"' << scenario_name << '"' << ','
            << message_id << ','
            << '"' << publish_time_iso << '"' << ','
            << publish_epoch << ','
            << '"' << topic << '"' << ','
            << qos << ','
            << payload.size() << ','
            << publish_rate_msgs_per_sec << ','
            << '"' << broker_host << '"' << ','
            << broker_port << ','
            << '"' << status << '"' << ','
            << '"' << notes << '"' << '\n';

        csv.flush();

        std::cout << "Published message_id=" << message_id
                  << " at " << publish_time_iso << '\n';

        ++message_id;
        std::this_thread::sleep_for(std::chrono::milliseconds(publish_interval_ms));
    }

    csv.close();
    std::cout << "Experiment finished. CSV saved to " << csv_filename << '\n';
    return 0;
}