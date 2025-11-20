#ifndef MY_SERVER_HPP_GUARD
#define MY_SERVER_HPP_GUARD

#include <vector>
#include <thread>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/signal_set.hpp>
#include <nlohmann/json.hpp>
#include "fwd_declare.hpp"

class Server {
public:
    using io_context = boost::asio::io_context;
    using tcp = boost::asio::ip::tcp;
    using signal_set = boost::asio::signal_set;
    using port_type = boost::asio::ip::port_type;
    using address = boost::asio::ip::address;

public:
    explicit
    Server(nlohmann::json const&);
    Server(std::string_view, port_type, unsigned);
    Server(address, port_type, unsigned);

    io_context& ioContext();
    io_context const& ioContext() const;

    void run();

private:
    void createListener();
    void signalsAwaiting();
    void threadsRun();

private:
    io_context ioc_;
    signal_set signals_;
    tcp::endpoint endpoint_;

    std::vector<std::thread> threads_;
};

#endif