#pragma once

#include <string>
#include <variant>

namespace common
{

  template <typename T, typename E = std::string>
  class Result
  {
  public:
    static Result ok(T value) { return Result(std::move(value), std::string{}, true); }
    static Result err(E error) { return Result(T{}, std::move(error), false); }

    [[nodiscard]] bool is_ok() const { return ok_; }
    [[nodiscard]] bool is_err() const { return !ok_; }

    [[nodiscard]] T &value() { return value_; }
    [[nodiscard]] const T &value() const { return value_; }
    [[nodiscard]] E &error() { return error_; }
    [[nodiscard]] const E &error() const { return error_; }

    [[nodiscard]] T value_or(T fallback) const
    {
      return ok_ ? value_ : std::move(fallback);
    }

    explicit operator bool() const { return ok_; }

  private:
    Result(T v, E e, bool ok) : value_(std::move(v)), error_(std::move(e)), ok_(ok) {}
    T value_{};
    E error_{};
    bool ok_ = false;
  };

  template <typename E>
  class Result<void, E>
  {
  public:
    static Result ok() { return Result(true); }
    static Result err(E error) { return Result(std::move(error), false); }

    [[nodiscard]] bool is_ok() const { return ok_; }
    [[nodiscard]] bool is_err() const { return !ok_; }
    [[nodiscard]] const E &error() const { return error_; }

    explicit operator bool() const { return ok_; }

  private:
    Result(bool ok) : ok_(ok) {}
    Result(E e, bool ok) : error_(std::move(e)), ok_(ok) {}
    E error_{};
    bool ok_ = false;
  };

} // namespace common