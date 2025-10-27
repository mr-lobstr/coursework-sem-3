#include <memory>
#include <thread>

#include "../headers/logger.hpp"
#include "../headers/utils.hpp"
#include "../headers/runtime_error.hpp"
#include "../headers/format_literal.hpp"

using namespace std;
using namespace std::chrono;
using namespace utils;
using boost::format;


void Logger::logFile(ofstream&& file) {
    logFile_ = move(file);
}


void Logger::logFile(string_view fileName) {
    logFile(ofstream{string{fileName}});
}


void Logger::log(string_view str) {
    if (not logFile_.is_open()) {
        Runtime("log file not specified");
    }

    auto mess = "[%s] (%s) %s"_fmt
        % this_thread::get_id()
        % strTime(system_clock::now())
        % str;

    lock_guard<mutex> guard(logMtx_);
    logFile_ << mess << '\n';
}


void Logger::log(format const& fmt) {
    log(fmt.str());
}