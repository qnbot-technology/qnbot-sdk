#include "example_support.hpp"

#include <cstdlib>
#include <iomanip>
#include <iostream>

namespace {

void print_emf_time(const std::optional<qnbot::GloveEmfTime>& emf_time) {
    if (!emf_time) return;
    std::cout << " ref_ms=" << emf_time->ref;
    if (emf_time->error) std::cout << " error_ms=" << *emf_time->error;
    if (emf_time->b_error) std::cout << " b_error_ms=" << *emf_time->b_error;
}

void print_emf(const qnbot::Sample<qnbot::GlovePose>& sample) {
    std::cout << std::setprecision(15);
    const auto& payload = sample.value.payload;
    if (!payload.hand) {
        std::cout << "emf hand absent\n";
    } else {
        const auto& hand = *payload.hand;
        std::cout << "emf hand state=" << (hand.fresh ? "fresh" : "held")
                  << " timestamp_ms=" << hand.timestamp_ms
                  << " received_ms=" << hand.received_monotonic_ms
                  << " fingertips=" << hand.fingertips.size();
        print_emf_time(hand.emf_time);
        std::cout << "\n";
    }
    if (!payload.wrist) {
        std::cout << "emf wrist absent\n";
        return;
    }
    const auto& wrist = *payload.wrist;
    std::cout << "emf wrist state=" << (wrist.fresh ? "fresh" : "held")
              << " valid=" << wrist.valid
              << " timestamp_ms=" << wrist.timestamp_ms
              << " received_ms=" << wrist.received_monotonic_ms;
    if (wrist.pose) {
        const auto& p = wrist.pose->position;
        std::cout << " position_m=[" << p[0] << "," << p[1] << "," << p[2]
                  << "]";
        const auto& q = wrist.pose->quaternion_xyzw;
        std::cout << " quaternion_xyzw=[" << q[0] << "," << q[1] << "," << q[2]
                  << "," << q[3] << "]";
    } else {
        std::cout << " position_m=none quaternion_xyzw=none";
    }
    print_emf_time(wrist.emf_time);
    std::cout << "\n";
}

} // namespace

int main(int argc, char** argv) {
    try {
        const auto options = example::parse_serial_options(
            argc, argv, example::SerialExample::emf);
        qnbot::Sdk sdk(example::serial_config(options.port, *options.side));
        auto glove = sdk.glove();

        auto device = glove.device();
        auto subscription =
            device.emf()
                .with_config(qnbot::SubscriptionConfig::fifo(512))
                .subscribe(print_emf);

        glove.start();
        std::cout << "running; press Ctrl+C to stop" << std::endl;
        glove.run_forever();
        static_cast<void>(subscription);
        glove.close();
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        return example::report_error(error);
    }
}
