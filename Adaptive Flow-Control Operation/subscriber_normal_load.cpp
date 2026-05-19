// subscriber_normal_load.cpp
// Normal Load Scenario (1 msg/sec) - Subscriber CSV Logger

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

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

int main() {
    const std::string scenario_name = "Normal Load";
    const std::string csv_filename = "normal_load_subscriber_log.csv";
    const std::string topic = "experiment/normal_load";

    std::ofstream csv(csv_filename, std::ios::out);
    if (!csv.is_open()) {
        std::cerr << "Failed to create CSV file: " << csv_filename << '\n';
        return 1;
    }

    // CSV header
    csv << "scenario,message_id,receive_time_iso,receive_epoch_ms,"
        << "topic,status,notes\n";

    std::cout << "Subscriber logger started for Normal Load scenario...\n";

    // ------------------------------------------------------------
    // Simulated receive loop for 10 messages.
    // In your real MQTT implementation, replace this with the
    // callback or blocking receive logic from Eclipse Paho MQTT C++.
    // ------------------------------------------------------------
    for (int message_id = 1; message_id <= 10; ++message_id) {
        const std::string receive_time_iso = now_iso8601_utc();
        const long long receive_epoch = now_epoch_ms();
        const std::string status = "received";
        const std::string notes = "Scenario X - subscriber side";

        csv << '"' << scenario_name << '"' << ','
            << message_id << ','
            << '"' << receive_time_iso << '"' << ','
            << receive_epoch << ','
            << '"' << topic << '"' << ','
            << '"' << status << '"' << ','
            << '"' << notes << '"' << '\n';

        csv.flush();

        std::cout << "Received message_id=" << message_id
                  << " at " << receive_time_iso << '\n';
    }

    csv.close();
    std::cout << "Subscriber CSV saved to " << csv_filename << '\n';
    return 0;
}