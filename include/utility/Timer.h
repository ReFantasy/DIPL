#pragma once
#include <cassert>
#include <chrono>
#include <utility>
#include <vector>

class Timer
{
public:
    using clock      = std::chrono::steady_clock;
    using time_point = clock::time_point;

    enum class State
    {
        Idle,
        Running,
        Suspended
    };

    Timer() = default;

    void Start()
    {
        _start_time = clock::now();
        _state      = State::Running;
    }

    void ReSet()
    {
        suspends.clear();
        Start();
    }

    void Suspend()
    {
        if (_state != State::Running)
        {
            assert(false && "Timer::Suspend() requires a running timer");
            return;
        }
        _suspend_time = clock::now();
        _state        = State::Suspended;
    }

    void Continue()
    {
        if (_state != State::Suspended)
        {
            assert(false && "Timer::Continue() requires a suspended timer");
            return;
        }
        suspends.emplace_back(_suspend_time, clock::now());
        _state = State::Running;
    }

    template<typename Duration = std::chrono::milliseconds>
    [[nodiscard]] auto Elapse() const
    {
        using rep             = std::common_type_t<typename Duration::rep, long long>;
        using result_duration = std::chrono::duration<rep, typename Duration::period>;

        if (_state == State::Idle)
        {
            return rep {0};
        }

        // 暂停期间以暂停时刻为终点，使正在进行的暂停也被排除
        const time_point end = (_state == State::Suspended) ? _suspend_time : clock::now();

        result_duration suspended {0};
        for (const auto& suspend : suspends)
        {
            suspended += std::chrono::duration_cast<result_duration>(suspend.second - suspend.first);
        }

        return (std::chrono::duration_cast<result_duration>(end - _start_time) - suspended).count();
    }

    State GetState() const noexcept { return _state; }

private:
    time_point                                     _start_time {};
    time_point                                     _suspend_time {};
    std::vector<std::pair<time_point, time_point>> suspends;
    State                                          _state = State::Idle;
};
