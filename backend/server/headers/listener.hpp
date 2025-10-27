#ifndef MY_LISTENER_HPP_GUARD
#define MY_LISTENER_HPP_GUARD

#include <memory>
#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/core.hpp>

class Listener
    : public std::enable_shared_from_this<Listener>
{
    using io_context = boost::asio::io_context;
    using tcp = boost::asio::ip::tcp;
    using err_code = boost::beast::error_code;

public:
    Listener(io_context&, tcp::endpoint);

    void run();

private:
    void do_accept();
    void on_accept(err_code, tcp::socket);

private:
    io_context& ioc_;
    tcp::acceptor acceptor_;
};

#endif