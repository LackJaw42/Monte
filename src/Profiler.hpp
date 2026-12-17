#pragma once

#include <array>
#include <chrono>
#include <cstddef>

class ScopedTimer {
public:
    using Clock = std::chrono::steady_clock;

    explicit ScopedTimer(double& milliseconds)
        : total_(milliseconds), start_(Clock::now()) {}

    ~ScopedTimer() {
        total_ += std::chrono::duration<double, std::milli>(Clock::now() - start_).count();
    }

    ScopedTimer(const ScopedTimer&) = delete;
    ScopedTimer& operator=(const ScopedTimer&) = delete;

private:
    double& total_;
    Clock::time_point start_;
};

class Profiler {
public:
    enum Stage {
        Input, UI, Setup, Transforms, Visibility, Batching, Upload, Draw,
        CpuFrame, Swap, Count
    };
    static constexpr std::size_t historySize = 60;

    void beginFrame() {
        current_.fill(0);
        start_ = ScopedTimer::Clock::now();
    }

    [[nodiscard]] ScopedTimer time(Stage stage) {
        return ScopedTimer(current_[stage]);
    }

    void finishCpuFrame() {
        current_[CpuFrame] = std::chrono::duration<double, std::milli>(
            ScopedTimer::Clock::now() - start_).count();
    }

    void endFrame() {
        // Replace the oldest sample and keep a running sum for each stage.
        for (std::size_t i = 0; i < Count; ++i)
            sums_[i] += current_[i] - history_[next_][i];
        history_[next_] = current_;
        next_ = (next_ + 1) % historySize;
        if (samples_ < historySize)
            ++samples_;
    }

    double last(Stage stage) const {
        return history_[(next_ + historySize - 1) % historySize][stage];
    }

    double average(Stage stage) const {
        return samples_ ? sums_[stage] / static_cast<double>(samples_) : 0.0;
    }

    std::size_t samples() const { return samples_; }

private:
    using Frame = std::array<double, Count>;
    Frame current_{};
    Frame sums_{};
    std::array<Frame, historySize> history_{};
    std::size_t next_ = 0;
    std::size_t samples_ = 0;
    ScopedTimer::Clock::time_point start_;
};
