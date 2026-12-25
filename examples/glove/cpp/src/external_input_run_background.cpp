#include <qnbot/glove.hpp>

#include "external_input_support.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <thread>
#include <unordered_set>

namespace {

void check_preparation(
    const qnbot::ReadChannel<qnbot::CaptureProgress>& capture_progress,
    const qnbot::ReadChannel<qnbot::CalibrationProgress>&
        calibration_progress) {
    if (const auto capture = capture_progress.latest()) {
        if (capture->value.session_state ==
            qnbot::CaptureSessionState::failed) {
            const auto message = capture->value.failure
                                     ? capture->value.failure->message
                                     : "unknown error";
            throw std::runtime_error("capture failed: " + message);
        }
        if (capture->value.session_state ==
            qnbot::CaptureSessionState::cancelled)
            throw std::runtime_error("capture was cancelled");
    }
    if (const auto calibration = calibration_progress.latest();
        calibration &&
        calibration->value.job.state == qnbot::CalibrationJobState::failed) {
        const auto message = calibration->value.job.failure
                                 ? calibration->value.job.failure->message
                                 : "unknown error";
        throw std::runtime_error("calibration failed: " + message);
    }
}

const char* quality_status_name(qnbot::CaptureStageQualityStatus status) {
    switch (status) {
    case qnbot::CaptureStageQualityStatus::not_started: return "not_started";
    case qnbot::CaptureStageQualityStatus::checking: return "checking";
    case qnbot::CaptureStageQualityStatus::passed: return "passed";
    case qnbot::CaptureStageQualityStatus::rejected: return "rejected";
    case qnbot::CaptureStageQualityStatus::unavailable: return "unavailable";
    case qnbot::CaptureStageQualityStatus::error: return "error";
    }
    return "unknown";
}

std::optional<std::string>
format_quality(const std::optional<qnbot::CaptureStageQualityReport>& quality) {
    if (!quality) return std::nullopt;
    std::string detail;
    if (quality->feedback) {
        detail = !quality->feedback->reason_en.empty()
                     ? quality->feedback->reason_en
                     : quality->feedback->reason;
    } else if (quality->diagnostic && !quality->diagnostic->empty()) {
        detail = *quality->diagnostic;
    }
    std::string summary = quality_status_name(quality->status);
    if (!detail.empty()) {
        summary += " (";
        summary += detail;
        summary += ')';
    }
    return summary;
}

void handle_capture_prompt(
    const qnbot::ReadChannel<qnbot::CaptureProgress>& capture_progress,
    const qnbot::CaptureControl& capture_control,
    std::unordered_set<std::string>& handled_request_ids,
    std::string& last_prompt) {
    if (const auto capture = capture_progress.latest()) {
        const auto& stage = capture->value.stage;
        if (stage.state == qnbot::CaptureStageState::collecting) {
            const auto prompt = stage.prompt_en && !stage.prompt_en->empty()
                                    ? *stage.prompt_en
                                    : stage.prompt;
            if (prompt != last_prompt) {
                std::cout << prompt << std::endl;
                last_prompt = prompt;
            }
            return;
        }
        last_prompt.clear();
        if (stage.state == qnbot::CaptureStageState::awaiting_confirmation &&
            stage.request_id &&
            handled_request_ids.count(*stage.request_id) == 0) {
            const std::string& prompt =
                stage.prompt_en && !stage.prompt_en->empty() ? *stage.prompt_en
                                                             : stage.prompt;
            if (const auto quality = format_quality(stage.quality)) {
                std::cout << prompt << ": quality=" << *quality << '\n';
            }
            std::cout << prompt << " [Y/r/n]: ";
            std::string answer;
            if (!std::getline(std::cin, answer)) {
                capture_control.cancel(*stage.request_id);
                throw std::runtime_error("capture was cancelled");
            }
            if (answer.empty() || answer == "y" || answer == "Y" ||
                answer == "yes" || answer == "YES") {
                capture_control.confirm(*stage.request_id);
            } else if (answer == "r" || answer == "R" || answer == "retry" ||
                       answer == "RETRY") {
                capture_control.retry(stage.stage_id);
            } else {
                capture_control.cancel(*stage.request_id);
                throw std::runtime_error("capture was cancelled");
            }
            handled_request_ids.insert(*stage.request_id);
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        const auto options = external_input_example::parse_options(argc, argv);
        qnbot::Sdk sdk(external_input_example::make_config(options));
        auto glove = sdk.glove();

        auto device = glove.device("external");
        auto pose = device.pose();
        auto output = device.output("hand");
        auto capture_progress = device.capture_progress();
        auto calibration_progress = device.calibration_progress("hand");
        auto capture_control = device.capture_control();
        std::unordered_set<std::string> handled_request_ids;
        std::string last_prompt;
        const auto output_subscription = output.subscribe(
            [](const qnbot::Sample<qnbot::HandJointCommand>& sample) {
                example::print_output(sample);
            });

        device.start();
        glove.run_background();
        const auto deadline =
            std::chrono::steady_clock::now() + std::chrono::seconds(60);
        std::uint64_t step = 1;
        while (!output.latest() &&
               std::chrono::steady_clock::now() < deadline) {
            check_preparation(capture_progress, calibration_progress);
            device.push_frame(external_input_example::frame(step));
            if (options.interaction ==
                qnbot::CaptureInteractionMode::external) {
                handle_capture_prompt(capture_progress, capture_control,
                                      handled_request_ids, last_prompt);
            }
            ++step;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        const auto latest_pose = pose.latest();
        const auto latest_output = output.latest();
        if (!latest_pose || !latest_output) {
            throw std::runtime_error(
                "external input did not publish retargeting output");
        }
        std::cout << "latest retargeting output sequence="
                  << latest_output->sequence << '\n';

        glove.request_stop();
        glove.join();
        glove.close();
        static_cast<void>(output_subscription);
        std::cout << "external background input complete\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        return example::report_error(error);
    }
}
