#ifndef MY_SESSION_HTTP_HPP_GUARD
#define MY_SESSION_HTTP_HPP_GUARD

#include <memory>
#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include "request.hpp"

class SessionHTTP
    : public std::enable_shared_from_this<SessionHTTP>
{
public:
    SessionHTTP(boost::asio::ip::tcp::socket&&);

    void run();

private:
    void do_read();
    void on_read(boost::beast::error_code);

    void do_write(boost::beast::http::message_generator&&);
    void on_write(bool, boost::beast::error_code);

    void do_close();

private:
    boost::beast::tcp_stream stream_;
    boost::beast::flat_buffer buffer_;
    Request request_;
};

#endif