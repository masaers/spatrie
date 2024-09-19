#pragma once
#include <chrono>
#include <functional>
#include <string>
#include <tuple>

namespace com::masaers
{
  template<typename Duration> std::string format_duration(Duration d);
  std::string format_duration_ns(std::size_t count);

  class Stopwatch
  {
  public:
    using Clock = std::chrono::high_resolution_clock;
    using Resolution = std::chrono::microseconds;
    void start();
    Clock::duration stop();
  protected:
    Clock::time_point start_m{};
  }; // Stopwatch

  class ScopedCallbackStopwatch : public Stopwatch
  {
  public:
    using Callback = std::function<void(Clock::duration)>;
    ScopedCallbackStopwatch(Callback callback);
    ~ScopedCallbackStopwatch();
  protected:
    Callback callback_m;
  }; // ScopedCallbackStopwatch

  class TimeTrial
  {
  public:
    using Clock = std::chrono::high_resolution_clock;
    ScopedCallbackStopwatch timer(const std::string& title);
  protected:
    std::vector<std::tuple<std::string, Clock::duration> > trials_m;
  }; // TimeTrial
  
} // com::masaers

#include <stopwatch.ipp>
