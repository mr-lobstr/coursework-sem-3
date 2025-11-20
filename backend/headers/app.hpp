#ifndef MY_APP_HPP_GUARD
#define MY_APP_HPP_GUARD

#include <vector>
#include <pqxx/pqxx>
#include <nlohmann/json.hpp>
#include "router.hpp"
#include "logger.hpp"
#include "handler.hpp"

class App {
    using Prep = void(*)(pqxx::connection&);
    using Preps = std::vector<Prep>;

public:
    App& operator=(App const&) = delete;
    App& operator=(App&&) = delete;

    void config(nlohmann::json const&);
    void config(std::istream&);
    nlohmann::json const& config() const;

    Endpoints const& endpoints() const;
    pqxx::connection& dbConnection() const;
    Transaction newTransaction() const;

    App& prepare(Prep);
    void run();

    boost::asio::io_context& ioContext() const;

public:
    static App& app();
    static Router& router();
    static Handler const& handler();
    static Logger& logger();

private:
    App() noexcept = default;
    void init();

private:
    nlohmann::json config_{};

    Logger logger_{};

    Endpoints endpoints_{};
    Router router_{endpoints_};
    Handler handler_{endpoints_};

    Preps preps{};

    boost::asio::io_context* ptrContext{};
};

#endif