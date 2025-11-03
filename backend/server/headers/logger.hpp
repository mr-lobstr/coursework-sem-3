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

    void operator()(std::string_view);
    void operator()(boost::format const&);

private:
    std::mutex logMtx_{};
    std::stringstream buff_{};
    std::fstream logFile_{};
};

#endif