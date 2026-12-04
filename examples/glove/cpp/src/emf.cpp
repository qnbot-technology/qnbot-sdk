#include "example_support.hpp"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <stdexcept>

#ifndef QNBOT_EXAMPLE_HAS_EMF_RATE
#define QNBOT_EXAMPLE_HAS_EMF_RATE 1
#endif

namespace {

#if QNBOT_EXAMPLE_HAS_EMF_RATE
qnbot::GloveEmfRate to_emf_rate(std::uint32_t rate_hz) {
    switch (rate_hz) {
    case 25: return qnbot::GloveEmfRate::hz_25;
    case 50: return qnbot::GloveEmfRate::hz_50;
    case 100: return qnbot::GloveEmfRate::hz_100;
    default: throw std::invalid_argument("--rate must be 25, 50, or 100");
    }
}
#endif

qnbot::ReadChannel<qnbot::GloveEmf>
select_emf_channel(const qnbot::GloveDevice& device,
                   std::optional<std::uint32_t> emf_rate_hz) {
#if QNBOT_EXAMPLE_HAS_EMF_RATE
    (void)device.enable_emf(to_emf_rate(emf_rate_hz.value_or(100)));
    return device.emf();
#else
    if (emf_rate_hz) {
        throw std::invalid_argument(
            "--rate requires a newer qnbot_glove package with GloveEmfRate "
            "support");
    }
    return device.emf();
#endif
}

} // namespace

int main(int argc, char** argv) {
    try {
        const auto options = example::parse_serial_options(
            argc, argv, example::SerialExample::emf);
#if !QNBOT_EXAMPLE_HAS_EMF_RATE
        if (options.emf_rate_hz) {
            throw std::invalid_argument(
                "--rate requires a newer qnbot_glove package with GloveEmfRate "
                "support");
        }
#endif
        qnbot::Sdk sdk(example::serial_config(options.port, *options.side));
        auto glove = sdk.glove();

        auto device = glove.device();
        auto subscription =
            select_emf_channel(device, options.emf_rate_hz)
                .subscribe([](const qnbot::Sample<qnbot::GloveEmf>& sample) {
                    const auto& payload = sample.value.payload;
                    if (payload.emf_time) {
                        std::cout << "emf ref_ms=" << payload.emf_time->ref;
                        if (auto error = payload.emf_time->error)
                            std::cout << " error_ms=" << *error;
                        if (auto error = payload.emf_time->b_error)
                            std::cout << " b_error_ms=" << *error;
                        std::cout << "\n";
                    }
                    for (const auto& channel : payload.channels) {
                        std::cout << "emf session=" << payload.session
                                  << " channel=" << unsigned(channel.channel_id)
                                  << " units=" << payload.units;
                        if (payload.frame_sequence)
                            std::cout << " frame_sequence="
                                      << *payload.frame_sequence;
                        if (payload.sync)
                            std::cout << " sync=" << *payload.sync;
                        auto print_matrix = [](const char* label,
                                               const auto& matrix) {
                            std::cout << " " << label << "=[";
                            for (const auto& row : matrix) {
                                std::cout << "[" << row[0] << "," << row[1]
                                          << "," << row[2] << "]";
                            }
                            std::cout << "]";
                        };
                        print_matrix("li", channel.li);
                        print_matrix("lq", channel.lq);
                        print_matrix("hi", channel.hi);
                        print_matrix("hq", channel.hq);
                        std::cout << "\n";
                    }
                });

        glove.start();
        example::InterruptStopGuard interrupt_stop(glove);
        std::cout << "running; press Ctrl+C to stop" << std::endl;
        interrupt_stop.start_watching();
        glove.run_forever();
        interrupt_stop.stop_watching();
        static_cast<void>(subscription);
        glove.close();
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        return example::report_error(error);
    }
}
