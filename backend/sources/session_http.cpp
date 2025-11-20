#include <boost/asio/dispatch.hpp>
#include "../headers/http_session.hpp"
#include "../headers/app.hpp"

using boost::asio::ip::tcp;
using boost::asio::dispatch;
using boost::beast::error_code;
using boost::beast::http::async_read;
using boost::beast::http::async_write;
using boost::beast::http::error;
using boost::beast::http::message_generator;

using ECode = boost::beast::error_code;
using namespace std;


SessionHTTP::SessionHTTP(tcp::socket&& socket)
    : stream_{move(socket)}
{}


void SessionHTTP::run() {
    dispatch(
        stream_.get_executor(),
        [shared_this = shared_from_this()] {
            shared_this->do_read();
        }
    );
}

void SessionHTTP::do_read() {
    request_ = {};
    auto time = App::app()
        .config()
        .at("app")
        .value("user_waiting_time_sec", 900);

    stream_.expires_after(chrono::seconds(time));

    async_read(
        stream_,
        buffer_,
        request_,
        [shared_this = shared_from_this()] (auto ec, auto _) {
            shared_this->on_read(ec);
        }
    );
}

void SessionHTTP::on_read(ECode ec) {
    if (ec == error::end_of_stream) {
        return do_close();
    }
    if (ec) {
        log("http session error: fail read: %s", ec.message());
    }

    do_write(App::app().handler().handle(request_));
}

void SessionHTTP::do_write(message_generator&& resp) {
    // bool keep_alive = resp.keep_alive();
    bool keep_alive = false;

    async_write(
        stream_,
        move(resp),
        [shared_this = shared_from_this(), keep_alive] (auto ec, auto _) {
            shared_this->on_write(keep_alive, ec);
        }
    );
}

void SessionHTTP::on_write(bool keep_alive, ECode ec) {
    if(ec) {
        log("http session error: fail write: %s", ec.message());
    }
    if(not keep_alive) {
        return do_close();
    }
    do_read();
}

void SessionHTTP::do_close() {
    ECode ec;
    stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
}