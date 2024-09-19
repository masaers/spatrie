#include <stopwatch.hpp>

#include <cinttypes>
#include <iomanip>
#include <iostream>
#include <sstream>


std::string com::masaers::format_duration_ns(std::size_t count)
{
  auto us_ns = std::div(count, 1000l);
  auto ms_us = std::div(us_ns.quot, 1000l);
  auto s_ms  = std::div(ms_us.quot, 1000l);
  auto m_s   = std::div(s_ms.quot, 60l);
  auto h_m   = std::div(m_s.quot, 60l);
  auto d_h   = std::div(h_m.quot, 24l);
  std::ostringstream result{};
  if (d_h.quot != 0) {
    result << d_h.quot << " days ";
  }
  if (d_h.quot + d_h.rem != 0) {
    result << std::setw(2) << std::setfill('0') << d_h.rem << ":";
  }
  result << std::setw(2) << std::setfill('0') << h_m.rem << ":"
	 << std::setw(2) << std::setfill('0') << m_s.rem;
  if (s_ms.rem + ms_us.rem + us_ns.rem != 0) {
    result << "." << std::setw(3) << std::setfill('0') << s_ms.rem;
  }
  if (ms_us.rem + us_ns.rem != 0) {
    result << "'" << std::setw(3) << std::setfill('0') << ms_us.rem;
  }
  if (us_ns.rem != 0) {
    result << "'" << std::setw(3) << std::setfill('0') << us_ns.rem;
  }
  return result.str();
}

com::masaers::ScopedCallbackStopwatch com::masaers::TimeTrial::timer(const std::string& title)
{
  std::size_t index = trials_m.size();
  trials_m.emplace_back(title, 0);
  return ScopedCallbackStopwatch([this, index](Clock::duration d) {
    auto& [ title, duration ] = this->trials_m[index];
    duration = d;
    std::cout << format_duration(d) << "\t" << title << std::endl;
  });
}
