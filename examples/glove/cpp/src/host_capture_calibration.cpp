#include <qnbot/glove.hpp>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

constexpr const char* operator_id = "default";
constexpr const char* left_source = "primary-glove-left";
constexpr const char* right_source = "primary-glove-right";
constexpr const char* target_name = "openxr_hand";
constexpr const char* builtin_skeleton_package_id =
    "qnbot_hand.dynamic_openxr_hand";
constexpr auto wait_timeout = std::chrono::minutes(5);

struct Options {
    std::vector<std::string> package_ids;
    bool force{false};
};

struct ConfiguredTarget {
    std::string package_id;
    std::string name;
};

Options parse_options(int argc, char** argv) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--package-id") {
            if (++index >= argc)
                throw std::invalid_argument("--package-id requires a value");
            const std::string package_id = argv[index];
            if (std::find(options.package_ids.begin(),
                          options.package_ids.end(),
                          package_id) == options.package_ids.end()) {
                options.package_ids.push_back(package_id);
            }
        } else if (argument == "--force") {
            options.force = true;
        } else {
            throw std::invalid_argument("unknown argument: " + argument);
        }
    }
    if (options.package_ids.empty())
        options.package_ids.push_back(builtin_skeleton_package_id);
    return options;
}

bool is_builtin_skeleton_package_id(const std::string& package_id) {
    std::string normalized;
    bool in_token = false;
    for (unsigned char ch : package_id) {
        const bool is_alnum = (ch >= '0' && ch <= '9') ||
                              (ch >= 'A' && ch <= 'Z') ||
                              (ch >= 'a' && ch <= 'z');
        if (is_alnum) {
            if (!in_token && !normalized.empty()) normalized.push_back('-');
            const char lower = (ch >= 'A' && ch <= 'Z')
                                   ? static_cast<char>(ch - 'A' + 'a')
                                   : static_cast<char>(ch);
            normalized.push_back(lower);
            in_token = true;
        } else {
            in_token = false;
        }
    }
    return normalized == "qnbot-hand-dynamic-openxr-hand";
}

std::vector<ConfiguredTarget>
configured_targets(const std::vector<std::string>& package_ids) {
    const auto ordinary_count = static_cast<std::size_t>(std::count_if(
        package_ids.begin(), package_ids.end(), [](const std::string& value) {
            return !is_builtin_skeleton_package_id(value);
        }));
    std::size_t ordinary_index = 0;
    bool skeleton_added = false;
    std::vector<ConfiguredTarget> targets;
    for (const auto& package_id : package_ids) {
        if (is_builtin_skeleton_package_id(package_id)) {
            if (!skeleton_added) {
                targets.push_back({package_id, "skeleton"});
                skeleton_added = true;
            }
            continue;
        }
        ++ordinary_index;
        targets.push_back(
            {package_id, ordinary_count == 1
                             ? target_name
                             : std::string(target_name) + "_" +
                                   std::to_string(ordinary_index)});
    }
    return targets;
}

qnbot::SdkConfig make_config(const std::vector<std::string>& package_ids) {
    qnbot::GloveConfig left;
    left.name = left_source;
    left.side = qnbot::Side::left;
    qnbot::GloveConfig right;
    right.name = right_source;
    right.side = qnbot::Side::right;

    qnbot::SdkConfig config;
    config.devices = {left, right};
    for (const auto& target : configured_targets(package_ids)) {
        if (is_builtin_skeleton_package_id(target.package_id)) continue;
        for (const auto& side_and_source :
             {std::make_pair(qnbot::Side::left, left_source),
              std::make_pair(qnbot::Side::right, right_source)}) {
            qnbot::TargetConfig configured;
            configured.name = target.name;
            configured.side = side_and_source.first;
            configured.source = qnbot::DeviceSelector{
                "glove", std::string(side_and_source.second), std::nullopt};
            configured.algorithms = {qnbot::TargetAlgorithm{target.package_id}};
            config.targets.push_back(std::move(configured));
        }
    }
    return config;
}

std::string select_target(const std::vector<ConfiguredTarget>& targets) {
    if (targets.size() == 1) return targets.front().name;
    for (std::size_t index = 0; index < targets.size(); ++index) {
        std::cout << index + 1 << ": " << targets[index].name << " ("
                  << targets[index].package_id << ")\n";
    }
    while (true) {
        std::cout << "target [1-" << targets.size() << "]: ";
        std::string answer;
        std::getline(std::cin, answer);
        try {
            const auto selected = static_cast<std::size_t>(std::stoul(answer));
            if (selected >= 1 && selected <= targets.size())
                return targets[selected - 1].name;
        } catch (const std::exception&) {
        }
        std::cout << "enter one of the listed target numbers\n";
    }
}

void update_or_wait(qnbot::Glove& glove) {
    const auto update = glove.update();
    if (update.sleep() == qnbot::SleepResult::no_tasks)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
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

qnbot::CaptureSession capture_side(qnbot::GloveDevice& device,
                                   qnbot::Glove& glove,
                                   const std::vector<std::string>& package_ids,
                                   bool force) {
    const auto readiness = device.capture_status(package_ids, operator_id);
    std::cout << device.source_id()
              << ": capture readiness=" << static_cast<int>(readiness.state)
              << '\n';
    for (const auto& stage : readiness.stages)
        std::cout << "  " << stage.stage_id << '\n';

    std::string last_prompt;
    auto session = device.start_capture(package_ids, operator_id, force);
    const auto deadline = std::chrono::steady_clock::now() + wait_timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto snapshot = session.snapshot();
        if (snapshot.state == qnbot::CaptureSessionState::completed) {
            if (!session.result())
                throw std::runtime_error(
                    "completed capture session has no result");
            return session;
        }
        if (snapshot.state == qnbot::CaptureSessionState::failed ||
            snapshot.state == qnbot::CaptureSessionState::cancelled) {
            throw std::runtime_error(
                snapshot.failure ? snapshot.failure->message
                                 : std::string("capture session stopped"));
        }

        const auto current = std::find_if(
            snapshot.stage_progress.begin(), snapshot.stage_progress.end(),
            [&](const qnbot::CaptureStageProgress& stage) {
                return snapshot.current_stage &&
                       stage.stage_id == *snapshot.current_stage;
            });
        if (current != snapshot.stage_progress.end() &&
            current->state == qnbot::CaptureStageState::collecting) {
            const auto prompt =
                current->prompt_en && !current->prompt_en->empty()
                    ? *current->prompt_en
                    : current->prompt;
            if (prompt != last_prompt) {
                std::cout << device.source_id() << " " << prompt << std::endl;
                last_prompt = prompt;
            }
        } else {
            last_prompt.clear();
        }
        if (current != snapshot.stage_progress.end() &&
            current->state == qnbot::CaptureStageState::awaiting_confirmation) {
            if (!snapshot.request_id) {
                session.cancel();
                throw std::runtime_error(
                    "capture confirmation is missing its request token");
            }
            const auto plan_stage = std::find_if(
                snapshot.plan.stages.begin(), snapshot.plan.stages.end(),
                [&](const qnbot::CapturePlanStage& stage) {
                    return snapshot.current_stage &&
                           stage.stage_id == *snapshot.current_stage;
                });
            std::string prompt = "Continue capture";
            if (plan_stage != snapshot.plan.stages.end()) {
                prompt = plan_stage->prompt_en.value_or(plan_stage->prompt);
            }
            for (const auto& stage : snapshot.stage_progress) {
                const char* state =
                    stage.state == qnbot::CaptureStageState::completed
                        ? "completed"
                    : stage.state == qnbot::CaptureStageState::skipped
                        ? "skipped"
                    : snapshot.current_stage &&
                            stage.stage_id == *snapshot.current_stage
                        ? "current"
                        : "pending";
                std::cout << "  " << stage.stage_id << ": " << state << '\n';
            }
            if (const auto quality = format_quality(current->quality)) {
                std::cout << "  quality: " << *quality << '\n';
            }
            std::cout << prompt << " [Enter / r / stage <id> / n]: ";
            std::string answer;
            if (!std::getline(std::cin, answer)) {
                session.cancel();
                throw std::runtime_error("capture cancelled by operator");
            }
            if (answer == "r" || answer == "R" || answer == "retry" ||
                answer == "RETRY") {
                session.retry(current->stage_id);
                continue;
            }
            if (answer.rfind("stage ", 0) == 0) {
                const auto stage_id = answer.substr(6);
                const auto selected = std::find_if(
                    snapshot.plan.stages.begin(), snapshot.plan.stages.end(),
                    [&](const qnbot::CapturePlanStage& stage) {
                        return stage.stage_id == stage_id;
                    });
                if ((snapshot.current_stage &&
                     stage_id == *snapshot.current_stage) ||
                    selected == snapshot.plan.stages.end()) {
                    std::cout << "choose a different listed stage\n";
                    continue;
                }
                session.retry(stage_id);
                continue;
            }
            if (answer.empty() || answer == "confirm" || answer == "y" ||
                answer == "Y" || answer == "yes" || answer == "YES") {
                session.confirm(*snapshot.request_id);
            } else {
                session.cancel();
                throw std::runtime_error("capture cancelled by operator");
            }
            continue;
        }
        update_or_wait(glove);
    }
    session.cancel();
    throw std::runtime_error("capture timed out");
}

void calibrate(qnbot::GloveDevice& device, qnbot::Glove& glove,
               const qnbot::CaptureSession& capture_session,
               const std::vector<std::optional<std::string>>& targets) {
    auto calibration = device.start_calibration(capture_session, targets);
    const auto deadline = std::chrono::steady_clock::now() + wait_timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto snapshot = calibration.snapshot();
        if (snapshot.state == qnbot::CalibrationSessionState::completed) {
            const auto results = calibration.result();
            if (!results) {
                calibration.close();
                throw std::runtime_error(
                    "completed calibration session has no result");
            }
            for (const auto& result : *results)
                std::cout << "saved calibration record for " << result.target_id
                          << '\n';
            calibration.close();
            return;
        }
        const auto failed = std::find_if(
            snapshot.jobs.begin(), snapshot.jobs.end(),
            [](const qnbot::CalibrationJobProgress& job) {
                return job.state == qnbot::CalibrationJobState::failed;
            });
        if (failed != snapshot.jobs.end()) {
            const std::string message = failed->failure
                                            ? failed->failure->message
                                            : "calibration failed";
            calibration.close();
            throw std::runtime_error(message);
        }
        if (snapshot.state == qnbot::CalibrationSessionState::cancelled) {
            calibration.close();
            throw std::runtime_error(
                "calibration cancelled: this attempt was interrupted");
        }
        update_or_wait(glove);
    }
    calibration.close();
    throw std::runtime_error("calibration timed out");
}

} // namespace

int main(int argc, char** argv) {
    try {
        const auto options = parse_options(argc, argv);
        const auto configured = configured_targets(options.package_ids);
        qnbot::Sdk sdk(make_config(options.package_ids));
        auto glove = sdk.glove();
        auto left_device = glove.device(left_source);
        auto right_device = glove.device(right_source);
        if (std::any_of(options.package_ids.begin(), options.package_ids.end(),
                        is_builtin_skeleton_package_id)) {
            static_cast<void>(left_device.skeleton());
            static_cast<void>(right_device.skeleton());
        }

        glove.start();
        left_device.start(qnbot::CalibrationMode::manual);
        right_device.start(qnbot::CalibrationMode::manual);

        auto left_session = capture_side(left_device, glove,
                                         options.package_ids, options.force);
        auto right_session = capture_side(right_device, glove,
                                          options.package_ids, options.force);
        const std::vector<std::optional<std::string>> targets{
            select_target(configured)};
        calibrate(left_device, glove, left_session, targets);
        calibrate(right_device, glove, right_session, targets);

        right_session.close();
        left_session.close();
        glove.close();
        std::cout << "Calibration results are saved and applied to retargeting "
                     "by the SDK.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "host capture and calibration failed: " << error.what()
                  << '\n';
        return 1;
    }
}
