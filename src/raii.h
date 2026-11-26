#pragma once

#include <functional>
#include <iostream>
#include <tuple>

template <typename... Args> struct RAII {
  using value_type = std::tuple<Args...>;
  using reference_type = value_type &;
  using fun_type = std::function<void(Args &...)>;
  value_type value;
  fun_type destructor;

  RAII(const value_type &val, fun_type dtor, fun_type check = nullptr) : value(val), destructor(dtor) {
    if (check)
      check(std::get<Args>(value)...);
  }

  RAII(const RAII &) = delete;
  RAII &operator=(const RAII &) = delete;
  RAII(RAII &&) = default;
  RAII &operator=(RAII &&) = default;

  ~RAII() {
    if (destructor)
      destructor(std::get<Args>(value)...);
  }
};

template <> struct RAII<> {
  using fun_type = std::function<void(void)>;
  fun_type destructor;

  RAII(fun_type dtor) : destructor(dtor) {}

  RAII(const RAII &) = delete;
  RAII &operator=(const RAII &) = delete;
  RAII(RAII &&) = default;
  RAII &operator=(RAII &&) = default;

  ~RAII() {
    if (destructor)
      destructor();
  }
};

template <> struct RAII<void> {
  using fun_type = std::function<void(void)>;
  fun_type destructor;

  RAII(fun_type dtor) : destructor(dtor) {}

  RAII(const RAII &) = delete;
  RAII &operator=(const RAII &) = delete;
  RAII(RAII &&) = default;
  RAII &operator=(RAII &&) = default;

  ~RAII() {
    if (destructor)
      destructor();
  }
};
