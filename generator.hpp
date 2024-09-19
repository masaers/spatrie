#pragma once
#include <coroutine>
#include <iterator>
#include <optional>
#include <utility>


namespace com::masaers
{
  template<std::movable T>
  class Generator
  {
  private:
    struct Promise;
    struct Iterator;
  public:
    using promise_type = Promise;
    using iterator = Iterator;
    using Handle = std::coroutine_handle<promise_type>;
    Generator() = default;
    Generator(const Generator&)= delete;
    Generator(Generator&& x) noexcept;
    explicit Generator(const Handle coroutine);
    ~Generator();
    Generator& operator=(const Generator&) = delete;
    Generator& operator=(Generator&& x);
    iterator begin();
    std::default_sentinel_t end() { return {}; }
  private:
    Handle handle_m;
  };

  template<std::movable T>
  struct Generator<T>::Promise
  {
    Generator<T> get_return_object();
    static void return_void() {}
    static std::suspend_always initial_suspend() noexcept { return {}; }
    static std::suspend_always final_suspend() noexcept { return {}; }
    std::suspend_always yield_value(T value) noexcept;
    void await_transform() = delete;
    [[noreturn]]
    static void unhandled_exception() { throw; }

    std::optional<T> value_m{};
  };

  template<std::movable T>
  struct Generator<T>::Iterator
  {
    explicit Iterator(const Generator<T>::Handle handle);
    void operator++();
    T& operator*() const;
    bool operator==(std::default_sentinel_t) const;
  private:
    Generator<T>::Handle handle_m{};
  };
} // namespace

#include <generator.ipp>
