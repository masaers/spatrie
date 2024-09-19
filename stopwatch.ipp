template<typename Duration>
inline std::string com::masaers::format_duration(Duration d)
{
  return format_duration_ns(std::chrono::duration_cast<std::chrono::nanoseconds>(d).count());
}

inline void com::masaers::Stopwatch::start()
{
  start_m = Clock::now();
}

inline com::masaers::Stopwatch::Clock::duration com::masaers::Stopwatch::stop()
{
  return Clock::now() - start_m;
}

inline com::masaers::ScopedCallbackStopwatch::ScopedCallbackStopwatch(Callback callback)
  : callback_m(callback)
{
  start();
}

inline com::masaers::ScopedCallbackStopwatch::~ScopedCallbackStopwatch()
{
  callback_m(stop());
}
