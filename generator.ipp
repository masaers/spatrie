template<std::movable T>
inline com::masaers::Generator<T>::Generator(const Handle coroutine)
  : handle_m{coroutine}
{}

template<std::movable T>
inline com::masaers::Generator<T>::~Generator()
{
  if (handle_m) {
    handle_m.destroy();
  }
}

template<std::movable T>
inline com::masaers::Generator<T>& com::masaers::Generator<T>::operator=(Generator&& x)
{
  if (this != x) {
    if (handle_m) {
      handle_m.destroy();
    }
    handle_m = std::exchange(x.handle_m, {});
  }
  return *this;
}

template<std::movable T>
inline com::masaers::Generator<T>::iterator com::masaers::Generator<T>::begin()
{
  if (handle_m) {
    handle_m.resume();
  }
  return iterator{handle_m};
}


template<std::movable T>
inline com::masaers::Generator<T> com::masaers::Generator<T>::Promise::get_return_object()
{
  return Generator<T>{ Handle::from_promise(*this) };
}

template<std::movable T>
inline std::suspend_always com::masaers::Generator<T>::Promise::yield_value(T value) noexcept
{
  value_m = std::move(value);
  return {};
}


template<std::movable T>
inline com::masaers::Generator<T>::Iterator::Iterator(const com::masaers::Generator<T>::Handle handle)
  : handle_m{handle}
{}

template<std::movable T>
inline void com::masaers::Generator<T>::Iterator::operator++()
{
  handle_m.resume();
}
    
template<std::movable T>
inline T& com::masaers::Generator<T>::Iterator::operator*() const
{
  return *handle_m.promise().value_m;
}

template<std::movable T>
inline bool com::masaers::Generator<T>::Iterator::operator==(std::default_sentinel_t) const
{
  return !handle_m || handle_m.done();
}
