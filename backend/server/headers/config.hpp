#ifndef MY_CONFIG_HPP_GUARD
#define MY_CONFIG_HPP_GUARD

#include <string>
#include <nlohmann/json.hpp>

struct AppConfig {
    AppConfig() noexcept = default;
    AppConfig(nlohmann::json const& j);
    AppConfig(std::istream& in);

public:
    std::string logFile{};
    std::string ip{};
    unsigned port{};
    unsigned threadsCnt{};
    unsigned userWaitingTime{};
};

struct DBConfig {
    DBConfig() noexcept = default;
    DBConfig(nlohmann::json const& j);
    DBConfig(std::istream& in);

    std::string connectionParams() const;

public:
    std::string database{};
    std::string password{};
    std::string user{};
    std::string host{};
    int port{};
};

#endif