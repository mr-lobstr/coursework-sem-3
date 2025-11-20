#include <iostream>
#include "../headers/server.hpp"
#include "../headers/listener.hpp"
#include "../headers/app.hpp"
#include "../headers/format_literal.hpp"

using namespace std;
using boost::asio::ip::make_address;
using json = nlohmann::json;
using sys_error = boost::system::system_error;


Server::Server(json const& j)
    : Server {
        j.at("app").value("ip", "127.0.0.1")
      , j.at("app").value("port", 10000)
      , j.at("app").value("max_threads_cnt", 2) - 1
    }
{}


Server::Server(string_view ip, port_type port, unsigned threadsCnt)
    : Server{make_address(ip), port, threadsCnt}
{}


Server::Server(address ip, port_type port, unsigned threadsCnt)
    : ioc_{threadsCnt}
    , signals_{ioc_, SIGINT, SIGTERM}
    , endpoint_{ip, port}
    , threads_(threadsCnt)
{}


Server::io_context& Server::ioContext() {
    return ioc_;
}


Server::io_context const& Server::ioContext() const {
    return ioc_;
}


void Server::run()
try {
    createListener();
    signalsAwaiting();
    threadsRun();
}  catch(sys_error const& e) {
    log("system error: %s", e.what());
} catch(exception const& e) {
    log("error: %s", e.what());
} catch(...) {
    log("unknown error");
}


void Server::createListener() {
    make_shared<Listener>(
        ioc_,
        endpoint_
    )->run();
}


void Server::signalsAwaiting() {
    signals_.async_wait([this] (auto a, auto b) {
        log("sig %s %s", a, b);
        ioc_.stop();
    });
}


void Server::threadsRun() {
    for (auto& th : threads_) {
        th = thread {
            [this] { ioc_.run(); }
        };
    }
    ioc_.run();

    for (auto& th : threads_) {
        th.join();
    };
}