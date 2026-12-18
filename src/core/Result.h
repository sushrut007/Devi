#pragma once

#include <QString>
#include <optional>
#include <utility>

namespace Devi {

struct Error {
    QString code;
    QString message;
};

template <typename T>
class Result {
public:
    static Result ok(T value) {
        Result r;
        r.m_value = std::move(value);
        return r;
    }

    static Result fail(QString code, QString message) {
        Result r;
        r.m_error = Error{std::move(code), std::move(message)};
        return r;
    }

    bool isOk() const noexcept { return m_value.has_value(); }
    explicit operator bool() const noexcept { return isOk(); }

    const T& value() const & { return *m_value; }
    T& value() & { return *m_value; }
    T&& value() && { return std::move(*m_value); }

    const Error& error() const & { return *m_error; }

private:
    Result() = default;
    std::optional<T> m_value;
    std::optional<Error> m_error;
};

template <>
class Result<void> {
public:
    static Result ok() {
        Result r;
        r.m_ok = true;
        return r;
    }

    static Result fail(QString code, QString message) {
        Result r;
        r.m_ok = false;
        r.m_error = Error{std::move(code), std::move(message)};
        return r;
    }

    bool isOk() const noexcept { return m_ok; }
    explicit operator bool() const noexcept { return m_ok; }
    const Error& error() const & { return *m_error; }

private:
    Result() = default;
    bool m_ok = false;
    std::optional<Error> m_error;
};

} // namespace Devi
