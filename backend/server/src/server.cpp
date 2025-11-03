#include <iostream>
#include "../headers/server.hpp"
#include "../headers/listener.hpp"
#include "../headers/app.hpp"
#include "../headers/format_literal.hpp"

using namespace std;
using boost::asio::ip::make_address;
using sys_error = boost::system::system_error;


Server::Server(AppConfig const& cfg)
    : Server{cfg.ip, cfg.port, cfg.threadsCnt}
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


void Server::run()
try {
    createListener();
    signalsAwaiting();
    threadsRun();
}  catch(sys_error const& e) {
    App::log()("system error: %s"_fmt % e.what());
} catch(exception const& e) {
    App::log()("error: %s"_fmt % e.what());
} catch(...) {
    App::log()("unknown error");
}


void Server::createListener() {
    make_shared<Listener>(
        ioc_,
        endpoint_
    )->run();
}


void Server::signalsAwaiting() {
    signals_.async_wait([this] (auto a, auto b) {
        App::log()("sig %s %s"_fmt % a % b);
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