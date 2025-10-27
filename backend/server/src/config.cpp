#include "../headers/config.hpp"
#include "../headers/runtime_error.hpp"
#include "../headers/format_literal.hpp"

using namespace std;
using json = nlohmann::json;

template <class T=string>
T configGet(json const& j, string_view name) 
try {
    return j.at(name).get<T>();
} catch(out_of_range const&) {
    throw Runtime("parameter '%s' is missing in config", name);
}


AppConfig::AppConfig(json const& j)
    : logFile{configGet(j, "log_file")}
    , ip{configGet(j, "ip")}
    , port{configGet<unsigned>(j, "port")}
    , threadsCnt{configGet<unsigned>(j, "max_threads_cnt")}
    , userWaitingTime{configGet<unsigned>(j, "user_waiting_time")}
{}


AppConfig::AppConfig(istream& in)
    : AppConfig(json::parse(in))
{}


DBConfig::DBConfig(json const& j)
    : database{configGet(j, "database")}
    , user{configGet(j, "user")}
    , host{configGet(j, "host")}
    , password{configGet(j, "password")}
    , port{configGet<unsigned>(j, "port")} 
{}


DBConfig::DBConfig(istream& in)
    : DBConfig(json::parse(in))
{}


string DBConfig::connectionParams() const {
    return (
        "dbname=%s user=%s password=%s host=%s port=%d"_fmt
        % database
        % user
        % password
        % host
        % port
    ).str();
}