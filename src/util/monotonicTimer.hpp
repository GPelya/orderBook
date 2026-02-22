#pragma once

#include <iostream>
#include <chrono>
#include <string_view>

// Measure and print time interval (RAII or lambda)
template <typename T = std::chrono::milliseconds>
class MonotonicTimer {
public:
    explicit MonotonicTimer(std::string_view name)
        : m_name(name),
          m_start(std::chrono::steady_clock::now())
    {}

    // Measure time of lambda calling
    static decltype(auto) measure(std::string_view name, auto&& func) {
        MonotonicTimer<T> t(name);
        return func();
    }

    ~MonotonicTimer() {
        const auto end = std::chrono::steady_clock::now();
        const auto duration = std::chrono::duration_cast<T>(end - m_start);

        std::cout << "[Timer] " << m_name << ": " << duration.count() << getUnitSuffix() << std::endl;
    }

    MonotonicTimer(const MonotonicTimer&) = delete;
    MonotonicTimer& operator=(const MonotonicTimer&) = delete;

private:
    std::string_view m_name;
    std::chrono::steady_clock::time_point m_start;

    constexpr const char* getUnitSuffix() const {
        if constexpr (std::is_same_v<T, std::chrono::nanoseconds>)
        {
            return " ns";
        }
        if constexpr (std::is_same_v<T, std::chrono::microseconds>)
        {
            return " us";
        }
        if constexpr (std::is_same_v<T, std::chrono::milliseconds>)
        {
            return " ms";
        }
        if constexpr (std::is_same_v<T, std::chrono::seconds>)
        {
            return " s";
        }
        return " units";
    }
};