#ifndef MY_LOGGER_HPP_GUARD
#define MY_LOGGER_HPP_GUARD

#include <mutex>
#include <fstream>
#include <string_view>
#include <sstream>
#include <boost/format.hpp>

class Logger {
public:
    Logger() noexcept = default;

    void logFile(std::fstream&&);
    void logFile(std::string_view);

    void run();

    void log(std::string_view);
    void log(boost::format const&);

private:
    std::mutex logMtx_{};
    std::stringstream buff_{};
    std::fstream logFile_{};
};


void log(std::string_view);
void log(boost::format);

template <class... Ts>
void log(boost::format fmt, Ts&&... ts) {
    log((fmt % ... % ts));
}

template <class... Ts>
void log(std::string_view str, Ts&&... ts) {
    log(
        boost::format{std::string{str}}
      , std::forward<Ts>(ts)...
    );
}


class LogGuard {
public:
    explicit LogGuard(std::string_view);
    explicit LogGuard(boost::format);

    template <class... Ts>
    LogGuard(boost::format fmt, Ts&&... ts)
        : LogGuard{(fmt % ... % ts)}
    {}

    template <class... Ts>
    LogGuard(std::string_view str, Ts&&... ts)
        : LogGuard{
            boost::format{std::string{str}}
          , std::forward<Ts>(ts)...
        }
    {}

    ~LogGuard() noexcept;

private:
    std::string logMess_{};
};

#endif