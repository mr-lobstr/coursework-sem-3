#include <string>
#include <sstream>
#include <iomanip>
#include "../headers/utils.hpp"
#include "../headers/runtime_error.hpp"

using namespace utils;
using namespace std;
using namespace std::chrono;

string utils::strTime(Timestamp const& tp) {
    auto time = system_clock::to_time_t(tp);

    if (tm* tm = localtime(&time); tm) {
        return (
            stringstream{} << put_time(tm, "%Y-%m-%d %H:%M:%S")
        ).str();
    }

    throw Runtime("localtime failed");
}


string utils::strTimeWithMs(Timestamp const& tp) {
    auto ms = duration_cast<milliseconds>(
        tp.time_since_epoch() % seconds(1)
    );
    auto strMs = (
        stringstream{"."} << setw(3) << ms.count()
    ).str();

    return strTime(tp) + strMs;
}


Timestamp utils::parseTimestamp(string const& str) {
    stringstream ss(str);
    tm t{};
    ss >> get_time(&t, "%Y-%m-%d %H:%M:%S");

    if (ss.fail()) {
        throw Runtime{"failed to parse time string"};
    }

    auto time = mktime(&t); 
    if (time == -1) {
        throw Runtime{"mktime failed"};
    }

    return system_clock::from_time_t(time);
}