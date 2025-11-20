#include <stdexcept>
#include "../headers/transaction.hpp"
#include "../headers/app.hpp"
#include "../headers/server.hpp"
#include "../headers/question_types.hpp"


using namespace std;
using namespace pqxx;
using boost::asio::io_context;
using json = nlohmann::json;


App& App::app() {
    static App app_{};
    return app_;
}


void App::config(json const& cfg) {
    log("set application config");
    config_ = cfg;
}


void App::config(istream& in) {
    log("set application config");
    config_ = json::parse(in);
}


json const& App::config() const {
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

    logger_.logFile(
        config_.at("app").value("log_file", "log.txt")
    );
    
    logger_.run();
    init();

    Server server{config_};
    ptrContext = &server.ioContext();
    server.run();
}


io_context& App::ioContext() const {
    return *ptrContext;
}


namespace {
    auto connectionParams(json const& j) {
        auto const& db = j.at("database");

        return (
            "dbname=%s user=%s password=%s host=%s port=%d"_fmt
            % db.at("name").get<string>()
            % db.value("user", "postgres")
            % db.value("password", "root")
            % db.value("host", "localhost")
            % db.value("port", 5432)
        ).str();
    }
}


connection& App::dbConnection() const {
    thread_local auto conn = [this] {
        connection conn{connectionParams(config_)};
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


void App::init() {
    auto txn = newTransaction();
    auto users = Users{txn}.getWhere("login='root'");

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
        Users{txn}.post(root);
        log("admin user created");
    } catch (exception const& e) {
        log("create admin user failed: %s", e.what());
    }

}