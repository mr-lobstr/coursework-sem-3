#include <stdexcept>
#include "../headers/transaction.hpp"
#include "../headers/app.hpp"
#include "../headers/server.hpp"

using namespace std;
using namespace pqxx;


App& App::app() {
    static App app_{};
    return app_;
}


void App::dbConfig(DBConfig const& cfg) {
    log("set database config");
    dbConfig_ = cfg;
}


void App::config(AppConfig const& cfg) {
    log("set application config");
    config_ = cfg;
}


DBConfig const& App::dbConfig() const {
    return dbConfig_;
}


AppConfig const& App::config() const {
    return config_;
}


Router& App::router() {
    return App::app().router_;
}


Endpoints const& App::endpoints() const {
    return endpoints_;
}


App& App::prepare(Prep call) {
    preps.push_back(call);
    return *this;
}


Handler const& App::handler() {
    return App::app().handler_;
}


Logger& App::logger() {
    return App::app().logger_;
}


void App::run() {
    log("application run");
    LogGuard guard {"application stop"};

    logger_.logFile(config_.logFile);
    logger_.run();

    createRoot();

    Server server{config_};
    server.run();
}


connection& App::dbConnection() const {
    thread_local auto conn = [this] {
        connection conn{dbConfig_.connectionParams()};
        log("new database connection");

        for (auto prep : preps) {
            prep(conn);
        }
        return conn;
    }();
    return conn;
}


Transaction App::newTransaction() const {
    return Transaction{dbConnection()};
}


void App::createRoot() {
    auto txn = newTransaction();
    auto users = txn.users().getWhere("login='root'");

    if (users.size() == 1) {
        return;
    }

    auto root = User{}
        .role(Role::admin)
        .login("root")
        .surname("-")
        .name("-")
        .middleName("-")
        .password("1234")
        .passwordStatus("set_admin");

    try {
        txn.users().post(root);
        log("admin user created");
    } catch (exception const& e) {
        log("create admin user failed: %s", e.what());
    }
}