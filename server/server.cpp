#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/version.hpp>
#include <boost/asio/bind_executor.hpp>
#include <boost/asio/dispatch.hpp>
#include <boost/asio/signal_set.hpp>
#include <boost/asio/strand.hpp>
#include <boost/make_unique.hpp>
#include <boost/optional.hpp>

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <queue>
#include <string>
#include <thread>
#include <vector>
#include <optional>

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;

using namespace std;
using tcp = boost::asio::ip::tcp;

// Return a reasonable mime type based on the extension of a file.
beast::string_view
mime_type(beast::string_view path)
{
    using beast::iequals;
    auto const ext = [&path]
    {
        auto const pos = path.rfind(".");
        if(pos == beast::string_view::npos)
            return beast::string_view{};
        return path.substr(pos);
    }();
    if(iequals(ext, ".htm"))  return "text/html";
    if(iequals(ext, ".html")) return "text/html";
    if(iequals(ext, ".php"))  return "text/html";
    if(iequals(ext, ".css"))  return "text/css";
    if(iequals(ext, ".txt"))  return "text/plain";
    if(iequals(ext, ".js"))   return "application/javascript";
    if(iequals(ext, ".json")) return "application/json";
    if(iequals(ext, ".xml"))  return "application/xml";
    if(iequals(ext, ".swf"))  return "application/x-shockwave-flash";
    if(iequals(ext, ".flv"))  return "video/x-flv";
    if(iequals(ext, ".png"))  return "image/png";
    if(iequals(ext, ".jpe"))  return "image/jpeg";
    if(iequals(ext, ".jpeg")) return "image/jpeg";
    if(iequals(ext, ".jpg"))  return "image/jpeg";
    if(iequals(ext, ".gif"))  return "image/gif";
    if(iequals(ext, ".bmp"))  return "image/bmp";
    if(iequals(ext, ".ico"))  return "image/vnd.microsoft.icon";
    if(iequals(ext, ".tiff")) return "image/tiff";
    if(iequals(ext, ".tif"))  return "image/tiff";
    if(iequals(ext, ".svg"))  return "image/svg+xml";
    if(iequals(ext, ".svgz")) return "image/svg+xml";
    return "application/text";
}

// Append an HTTP rel-path to a local filesystem path.
// The returned path is normalized for the platform.
std::string
path_cat(
    beast::string_view base,
    beast::string_view path)
{
    if(base.empty())
        return std::string(path);
    std::string result(base);
#ifdef BOOST_MSVC
    char constexpr path_separator = '\\';
    if(result.back() == path_separator)
        result.resize(result.size() - 1);
    result.append(path.data(), path.size());
    for(auto& c : result)
        if(c == '/')
            c = path_separator;
#else
    char constexpr path_separator = '/';
    if(result.back() == path_separator)
        result.resize(result.size() - 1);
    result.append(path.data(), path.size());
#endif
    return result;
}

// Return a response for the given request.
//
// The concrete type of the response message (which depends on the
// request), is type-erased in message_generator.

http::message_generator handle_request(http::request<http::string_body>&& req) {
    using Response = http::response<http::string_body>;
    using http::status;
    using http::field;

    auto const response_template = [&] (status status_, std::string const& body) {
        Response res{status_, req.version()};

        res.set(field::server, BOOST_BEAST_VERSION_STRING);
        res.set(field::content_type, "text/plain");
        res.keep_alive(req.keep_alive());
        res.body() = move(body);
        res.prepare_payload();

        return res;
    };

    auto const bad_request = [&] (std::string_view why) {
        return response_template(
            status::bad_request,
            string(why)
        );
    };

    auto const not_found = [&] (std::string_view target) {
        return response_template(
            status::not_found,
            "The resource '" + string(target) + "' was not found."
        );
    };

    auto const server_error = [&] (std::string_view what) {
        return response_template(
            status::internal_server_error,
            "An error occurred: '" + string(what) + "'"
        );
    };


    // Make sure we can handle the method
    // if( req.method() != http::verb::get &&
    //     req.method() != http::verb::head)
    //     return bad_request("Unknown HTTP-method");

    // // Request path must be absolute and not contain "..".
    // if( req.target().empty() ||
    //     req.target()[0] != '/' ||
    //     req.target().find("..") != beast::string_view::npos)
    //     return bad_request("Illegal request-target");

    //----------------- КАКАЯ-ТО ОБРАБОТКА
    cout << req << endl;

    return response_template(status::ok, req.body());
}

//------------------------------------------------------------------------------

// Report a failure
void fail(beast::error_code ec, char const* what){
    std::cerr << what << ": " << ec.message() << "\n";
}

// Handles an HTTP server connection
class HTTP_session
    : public std::enable_shared_from_this<HTTP_session>
{
    beast::tcp_stream stream_;
    beast::flat_buffer buffer_;
    
    static constexpr std::size_t queue_limit = 16; // max responses
    std::queue<http::message_generator> response_queue_;


    std::optional<http::request_parser<http::string_body>> parser_;

public:
    HTTP_session(tcp::socket&& socket)
        : stream_(move(socket))
    {}

    void run() {
        net::dispatch(
            stream_.get_executor(),
            [shared_this = shared_from_this()] {
                shared_this->do_read();
            }
        );
    }

private:
    void do_read() {
        cout << "do_read" << endl;
        parser_.emplace();
        stream_.expires_after(std::chrono::seconds(50));

        http::async_read(
            stream_,
            buffer_,
            *parser_,
            [shared_this = shared_from_this()] (auto ec, auto ignored) {
                shared_this->on_read(ec);
            }
        );
    }

    void on_read(beast::error_code ec) {
        cout << "on_read" << endl;

        if (ec == http::error::end_of_stream) {
            return do_close();
        }

        if (ec) {
            return fail(ec, "read");
        }

        queue_write(handle_request(parser_->release()));

        if (response_queue_.size() < queue_limit) {
            do_read();
        }
    }

    void queue_write(http::message_generator response) {
        cout << "queue_write" << endl;
        response_queue_.push(move(response));

        if (response_queue_.size() == 1) {
            do_write();
        }
    }

    void do_write() {
        cout << "do_write" << endl;

        if(not response_queue_.empty()) {
            bool keep_alive = response_queue_.front().keep_alive();

            beast::async_write(
                stream_,
                move(response_queue_.front()),
                [&, shared_this = shared_from_this()] (auto ec, auto ignored) {
                    shared_this->on_write(keep_alive, ec);
                }
            );
        } else {
            cout << "OOOP" << endl;
        }
    }

    void on_write(bool keep_alive, beast::error_code ec) {
        cout << "on_write" << endl;

        if(ec) {
            return fail(ec, "write");
        }

        if(not keep_alive) {
            return do_close();
        }

        if(response_queue_.size() == queue_limit) {
            do_read();
        }

        response_queue_.pop();
        do_write();
    }

    void do_close() {
        beast::error_code ec;
        stream_.socket().shutdown(tcp::socket::shutdown_send, ec);

        // At this point the connection is closed gracefully
    }
};

class Listener
    : public std::enable_shared_from_this<Listener>
{
    net::io_context& ioc_;
    tcp::acceptor acceptor_;

public:

#define FAIL_IF(ec, what) if (ec) { fail(ec, what); return; }

    Listener(net::io_context& ioc, tcp::endpoint endpoint)
        : ioc_(ioc)
        , acceptor_(net::make_strand(ioc))
    {
        beast::error_code ec;

        acceptor_.open(endpoint.protocol(), ec);
        FAIL_IF(ec, "open");
        
        // на случай если система не успела освободить этот endpoint
        acceptor_.set_option(net::socket_base::reuse_address(true), ec);
        FAIL_IF(ec, "set_option");

        acceptor_.bind(endpoint, ec);
        FAIL_IF(ec, "bind");

        acceptor_.listen(net::socket_base::max_listen_connections, ec);
        FAIL_IF(ec, "listen");
    }

    void run() {
        net::dispatch(
            acceptor_.get_executor(),
            [shared_this = shared_from_this()] {
                shared_this->do_accept();
            }
        );
    }

private:
    void do_accept() {
        acceptor_.async_accept(
            net::make_strand(ioc_),
            [shared_this = shared_from_this()] (auto ec, tcp::socket socket) {
                shared_this->on_accept(ec, move(socket));
            }
        );
    }

    void on_accept(beast::error_code ec, tcp::socket socket) {
        if(ec) {
            fail(ec, "accept");
        } else {
            make_shared<HTTP_session>(move(socket))->run();
        }

        do_accept();
    }
};

//------------------------------------------------------------------------------

int main(int argc, char* argv[]) {
    // if (argc != 4) {
    //     cerr << "Usage: advanced-server <address> <port> <doc_root> <threads>\n"
    //             "Example:\n"
    //             "\tadvanced-server 0.0.0.0 8080 . 1\n";

    //     return EXIT_FAILURE;
    // }

    char* argv2[] = {
        "name",
        "127.0.0.1",
        "9000",
        "10"
    };

    auto const address = net::ip::make_address(argv2[1]);
    auto const port = static_cast<unsigned short>(std::atoi(argv2[2]));
    auto const threads_cnt = std::max<int>(1, std::atoi(argv2[3]));

    // The io_context is required for all I/O
    net::io_context ioc{threads_cnt};

    // Create and launch a listening port
    std::make_shared<Listener>(
        ioc,
        tcp::endpoint{address, port}
    )->run();

    // Capture SIGINT and SIGTERM to perform a clean shutdown
    net::signal_set signals(ioc, SIGINT, SIGTERM);

    signals.async_wait([&] (auto, auto) {
        ioc.stop();
    });

    vector<thread> threads(threads_cnt - 1);

    for (auto& th : threads) {
        th = thread(
            [&ioc] { ioc.run(); }
        );
    }

    ioc.run();

    for (auto& th : threads) {
        th.join();
    };

    return EXIT_SUCCESS;
}