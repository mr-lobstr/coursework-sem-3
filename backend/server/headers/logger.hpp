#ifndef MY_LOGGER_HPP_GUARD
#define MY_LOGGER_HPP_GUARD

#include <fstream>
#include <string_view>
#include <mutex>
#include <boost/format.hpp>

class Logger {
public:
    Logger() noexcept = default;

    void logFile(std::ofstream&&);
    void logFile(std::string_view);
    void log(std::string_view);
    void log(boost::format const&);

private:
    std::mutex logMtx_{};
    std::ofstream logFile_{};
};

#endif