#ifndef MY_APP_HPP_GUARD
#define MY_APP_HPP_GUARD

#include <vector>
#include <pqxx/pqxx>
#include "router.hpp"
#include "logger.hpp"
#include "handler.hpp"
#include "config.hpp"

class App {
    using Prep = void(*)(pqxx::connection&);
    using Preps = std::vector<Prep>;

public:
    App& operator=(App const&) = delete;
    App& operator=(App&&) = delete;

    void dbConfig(DBConfig const&);
    DBConfig const& dbConfig() const;

    void config(AppConfig const&);
    AppConfig const& config() const;

    static
    Router& router();
    static
    Handler const& handler();
    static
    Logger& logger();

    Endpoints const& endpoints() const;
    pqxx::connection& dbConnection() const;
    Transaction newTransaction() const;

    App& prepare(Prep);
    void run();

public:
    static
    App& app();

private:
    App() noexcept = default;
    void createRoot();

private:
    DBConfig dbConfig_{};
    AppConfig config_{};

    Logger logger_{};

    Endpoints endpoints_{};
    Router router_{endpoints_};
    Handler handler_{endpoints_};

    Preps preps{};
};

#endif