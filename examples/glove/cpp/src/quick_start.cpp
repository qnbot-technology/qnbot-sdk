#include <qnbot/glove.hpp>

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <thread>
#include <utility>

namespace {

static_assert(std::atomic<int>::is_always_lock_free,
              "SIGINT flag must be lock-free");
std::atomic<int> stop_requested{0};

void handle_sigint(int signum) noexcept {
    stop_requested.store(1, std::memory_order_relaxed);
    std::signal(signum, &handle_sigint);
}

class InterruptStopGuard {
public:
    explicit InterruptStopGuard(qnbot::Glove& glove) : glove_(glove) {
        stop_requested.store(0, std::memory_order_relaxed);
        std::signal(SIGINT, &handle_sigint);
    }

    ~InterruptStopGuard() {
        stop_watching();
        std::signal(SIGINT, SIG_DFL);
    }

    InterruptStopGuard(const InterruptStopGuard&) = delete;
    InterruptStopGuard& operator=(const InterruptStopGuard&) = delete;

    bool interrupted() const noexcept {
        return stop_requested.load(std::memory_order_relaxed) != 0;
    }

    void start_watching() {
        if (watcher_.joinable()) return;
        done_.store(false, std::memory_order_relaxed);
        watcher_ = std::thread([this]() { watch(); });
    }

    void stop_watching() {
        done_.store(true, std::memory_order_release);
        if (watcher_.joinable()) {
            watcher_.join();
        }
    }

private:
    void watch() const {
        while (!done_.load(std::memory_order_acquire)) {
            if (interrupted()) {
                try {
                    glove_.request_stop();
                } catch (const qnbot::LifecycleError&) {
                } catch (const std::exception&) {
                    return;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }

    qnbot::Glove& glove_;
    std::atomic<bool> done_{false};
    std::thread watcher_;
};

} // namespace

int main() {
    try {
        qnbot::SdkConfig config;
        config.devices = {qnbot::GloveConfig{}};

        qnbot::Sdk sdk(std::move(config));
        auto glove = sdk.glove();

        auto device = glove.device();
        const auto subscription = device.pose().subscribe(
            [](const qnbot::Sample<qnbot::GlovePose>& sample) {
                std::cout << "pose sequence=" << sample.sequence
                          << " fingertips="
                          << sample.value.payload.hand->fingertips.size()
                          << '\n';
            });

        glove.start();
        InterruptStopGuard interrupt_stop(glove);
        std::cout << "running; press Ctrl+C to stop" << std::endl;
        interrupt_stop.start_watching();
        glove.run_forever();
        interrupt_stop.stop_watching();
        static_cast<void>(subscription);
        glove.close();
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "qnbot quick start failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
