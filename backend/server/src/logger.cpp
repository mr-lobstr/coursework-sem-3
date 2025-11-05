#include <memory>
#include <thread>

#include "../headers/logger.hpp"
#include "../headers/utils.hpp"
#include "../headers/runtime_error.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/app.hpp"

using namespace std;
using namespace std::chrono;
using namespace utils;
using boost::format;


void Logger::logFile(fstream&& file) {
    logFile_ = move(file);
}


void Logger::logFile(string_view fileName) {
    logFile(fstream{string{fileName}, ios::app});
}

#include <iostream>

void Logger::run() {
    lock_guard<mutex> guard(logMtx_);

    if (not logFile_.is_open()) {
        throw Runtime("log file not specified");
    }
    logFile_ << buff_.str();
    cout << buff_.str();
}


void Logger::log(string_view str) {
    auto mess = "[%s] (%s) %s"_fmt
        % this_thread::get_id()
        % strTime(system_clock::now())
        % str;

    lock_guard<mutex> guard(logMtx_);
    if (logFile_.is_open()) {
        logFile_ << mess << '\n';
        cout << mess << '\n';
    } else {
        buff_ << mess << '\n';
        cout << mess << '\n';
    }
}


void Logger::log(format const& fmt) {
    log(fmt.str());
}


void log(string_view str) {
    App::logger().log(str);
}


void log(format fmt) {
    App::logger().log(fmt);
}


LogGuard::LogGuard(string_view str)
    : logMess_{str}
{}


LogGuard::LogGuard(format fmt)
    : logMess_{fmt.str()}
{}


LogGuard::~LogGuard() noexcept
try {
    log(logMess_);
} catch(...) {
    terminate();
}