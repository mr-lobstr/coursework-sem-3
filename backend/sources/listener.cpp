#include <boost/asio/dispatch.hpp>
#include <boost/asio/strand.hpp>
#include "../headers/listener.hpp"
#include "../headers/http_session.hpp"
#include "../headers/app.hpp"

using namespace std;
using boost::asio::dispatch;
using boost::asio::make_strand;
using boost::asio::socket_base;


#define FAIL_IF(ec, what)                                           \
    if (ec) {                                                       \
        log("listener error: fail %s: %s", (what), ec.message());   \
        return;                                                     \
    }


Listener::Listener(io_context& ioc, tcp::endpoint endpoint)
    : ioc_(ioc)
    , acceptor_(make_strand(ioc))
{
    err_code ec;

    acceptor_.open(endpoint.protocol(), ec);
    FAIL_IF(ec, "open");
    
    acceptor_.set_option(socket_base::reuse_address(true), ec);
    FAIL_IF(ec, "set_option");

    acceptor_.bind(endpoint, ec);
    FAIL_IF(ec, "bind");

    acceptor_.listen(socket_base::max_listen_connections, ec);
    FAIL_IF(ec, "listen");
}


void Listener::run() {
    dispatch(
        acceptor_.get_executor(),
        [shared_this = shared_from_this()] {
            shared_this->do_accept();
        }
    );
}


void Listener::do_accept() {
    acceptor_.async_accept(
        make_strand(ioc_),
        [shared_this = shared_from_this()] (auto ec, tcp::socket socket) {
            shared_this->on_accept(ec, move(socket));
        }
    );
}


void Listener::on_accept(err_code ec, tcp::socket socket) {
    if(ec) {
        log("listener error: fail accept: %s", ec.message());
    } else {
        auto endpoint = socket.remote_endpoint();
        auto ip = endpoint.address().to_string();
        auto port = endpoint.port();

        log("new client connection: %s:%s", ip, port);

        make_shared<SessionHTTP>(
            move(socket)
        )->run();
    }
    do_accept();
}
