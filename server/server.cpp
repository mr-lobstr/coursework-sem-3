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
#include <boost/url/url.hpp>
#include <boost/format.hpp>

#include <pqxx/pqxx>

#include <algorithm>
#include <map>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <queue>
#include <string>
#include <thread>
#include <vector>
#include <optional>
#include <boost/algorithm/algorithm.hpp>
#include <regex>
#include <nlohmann/json.hpp>

using namespace std;
using json = nlohmann::json;

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;

using namespace std;
using tcp = boost::asio::ip::tcp;
using format = boost::format;

class Logic {
public:
    struct Config {
        Config() = default;

        Config(std::istream& configIn) {
            auto jsonConfig = json::parse(configIn);

            #define SET(field) field = jsonConfig[#field].get<decltype(field)>();

            SET(database);
            SET(user);
            SET(password);
            SET(host);
            port = jsonConfig["port"].get<int>();
        }
    
    public:
        std::string database{};
        std::string user{};
        std::string password{};
        std::string host{};
        int port{};
    };

    class Session {
        static
        string getOptions(Config const& config) {
            return (
                format("dbname=%s user=%s password=%s host=%s port=%d")
                % config.database
                % config.user
                % config.password
                % config.host
                % config.port
            ).str();
        }

    public:
        Session(Config const& config)
            : connection_(getOptions(config))
            , work_(connection_)
        {}

        ~Session() {
            work_.commit();
        }

        pqxx::result exec(string const& query) {
            return work_.exec(query);
        }

        pqxx::result exec(boost::format const& query) {
            return work_.exec(query.str());
        }

    private:
        pqxx::connection connection_;
        pqxx::work work_;
    };

private:
    Logic() = default;

public:
    static Logic& start(Config const&);

    class Role {
        friend Logic& Logic::start(Config const&);
        
        static map<string_view, Role*> roles;
    
    public:
        static Role Admin;
        static Role Teacher;
        static Role Student;

    public:
        Role(string name)
            : name_(move(name))
        {
            roles.insert({name_, this});
        }

        ~Role() {
            roles.erase(name_);
        }

        int id() const {
            if (id_ == -1) throw runtime_error(
                "id еще не назначен"
            );

            return id_;
        }

        string const& name() const {
            return name_;
        }
    
    private:
        int id_ = -1;
        string name_;
    
    private:
        void setId(int id) {
            id_ = id;
        }

        static
        pqxx::result getRoles(Session& session) {
            return session.exec("SELECT * FROM roles;");
        }

        static
        void setRolesId(Session& session) {
            for (auto const& row : getRoles(session)) {              
                auto [id, name] = row.as<int, string>();
                    
                try {
                    roles.at(name)->setId(id);
                } catch (out_of_range) {
                    throw runtime_error("неизвестное имя роли: " + name);
                };
            }
        }

        static
        void insertRoles(Session& session) {
            string query = "INSERT INTO roles (name) VALUES";

            for (auto& [name, _] : roles) {
                query += " ('" + string(name) + "'),";
            }
            
            query.back() = ';';

            session.exec(query);
        }
    };

private:
    bool isStarted = false;
    Config config{};

    void startAssert() {
        if (not isStarted) throw runtime_error(
            "start не был вызван"
        );
    }

    void firstStartAssert() {
        if (isStarted) throw runtime_error(
            "start может быть вызван только один раз"
        );
    }
    
public:
    Logic& operator=(Logic const&) = delete;
    Logic& operator=(Logic&&) = delete;

    static
    Logic& get() {
        static Logic logic_{};
        return logic_;
    }

};
 
Logic& Logic::start(Config const& config) {
    auto& logic = get();

    logic.firstStartAssert();
    logic.isStarted = true;
    logic.config = config;

    Session settingRoles(config);
    
    if (Role::getRoles(settingRoles).empty()) {
        Role::insertRoles(settingRoles);
    }

    Role::setRolesId(settingRoles);

    return logic;
}

map<string_view, Logic::Role*> Logic::Role::roles{};

#define DEF_ROLE(name) Logic::Role Logic::Role::name(#name);

DEF_ROLE(Admin);
DEF_ROLE(Teacher);
DEF_ROLE(Student);


class HandlerManager {
    using Self = HandlerManager;

private:
    using Request = http::request<http::string_body>;
    using Params = std::map<std::string, std::string>;
    using ParamsNames = std::vector<std::string>;
    using Handler = std::function<void(Request, Params)>;

    using VerbAndPath = pair<http::verb, std::string>;

    struct RegexHandler {
        VerbAndPath vp{};
        ParamsNames pNames{};
        Handler handler{};
    };

public:
    Self& setHandler(VerbAndPath vp, Handler handler) {
        handlers_[move(vp)] = move(handler);
        return *this;
    }

    Self& setHandler(VerbAndPath vp, ParamsNames pNames, Handler handler) {
        regex_handlers_.push_back({
            move(vp),
            move(pNames),
            move(handler)
        });

        return *this;
    }

    void match(Request request) {
        using boost::urls::url;

        VerbAndPath vp {
            request.method(),
            url(request.target()).path()
        };

        if (auto it = handlers_.find(vp); it != handlers_.end()) {
            return it->second(move(request), {});
        }

        for (auto const& [_, pNames, handler] : regex_handlers_) {
            auto const& [verb, path] = _;
            auto const& [reqVerb, reqPath] = vp;
            
            if (verb != reqVerb) {
                continue;
            }
                       
            if (smatch match; regex_match(reqPath, match, regex(path))) {
                Params params;
    
                for (size_t i = 1; i < match.size(); ++i) {
                    params[pNames[i - 1]] = match[i].str();
                }

                return handler(move(request), move(params));
            }
        }
    }
    
private:
    std::map<VerbAndPath, Handler> handlers_{};
    std::vector<RegexHandler> regex_handlers_{};
};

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

HandlerManager handleManager{};

void setHandlers() {
    using http::verb;

    handleManager.setHandler(
        {
            verb::get, "/test/dir"
        },
        [] (auto req, auto ignored) {
            cout << "!!!! GET /test/dir !!!!" << endl;
        }
    ).setHandler(
        {
            verb::post, "/test/dir"
        },
        [] (auto req, auto ignored) {
            cout << "!!!! POST /test/dir !!!!" << endl;
        }
    ).setHandler(
        {
            verb::get, "/items/(\\d+).*"
        },
        {
            "item_id"
        },
        [] (auto req, auto params) {
            cout << "!!!! GET /items/" << params["item_id"] << " !!!!" << endl;
            cout << req.target() << endl;
            auto p = boost::urls::url(req.target()).encoded_params();
            cout << p.size() << endl;


            for (auto [k, v, _] : p) {
                cout << k << " " << v << " " << _ << endl;
            }
        }
    );
}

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


    handleManager.match(req);

    //----------------- КАКАЯ-ТО ОБРАБОТКА
    // cout << req << endl << endl;
    
    // boost::urls::url u(req.target());

    // cout << u.encoded_fragment() << endl;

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
    http::request<http::string_body> request_;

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
        // cout << "do_read" << endl;
        request_ = {};
        stream_.expires_after(std::chrono::seconds(50));

        http::async_read(
            stream_,
            buffer_,
            request_,
            [shared_this = shared_from_this()] (auto ec, auto ignored) {
                shared_this->on_read(ec);
            }
        );
    }

    void on_read(beast::error_code ec) {
        // cout << "on_read" << endl;

        if (ec == http::error::end_of_stream) {
            return do_close();
        }

        if (ec) {
            return fail(ec, "read");
        }

        do_write(handle_request(move(request_)));
    }

    void do_write(http::message_generator&& response) {
        // cout << "do_write" << endl;

        bool keep_alive = response.keep_alive();
        // cout << "keeep: " << keep_alive<< endl;

        beast::async_write(
            stream_,
            move(response),
            [shared_this = shared_from_this(), keep_alive] (auto ec, auto ignored) {
                shared_this->on_write(keep_alive, ec);
            }
        );
    }

    void on_write(bool keep_alive, beast::error_code ec) {
        // cout << "on_write" << endl;

        if(ec) {
            return fail(ec, "write");
        }

        if(not keep_alive) {
            return do_close();
        }

        do_read();
    }

    void do_close() {
        beast::error_code ec;
        stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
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
#include <fstream>

int main(int argc, char* argv[]) {
    setHandlers();

    char* argv2[] = {
        "name",
        "127.0.0.1",
        "9000",
        "1"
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

    ifstream config("config.json");
    Logic::start(config);

    cout << Logic::Role::Admin.id() << " "
         << Logic::Role::Student.id() << " "
         << Logic::Role::Teacher.id() << " ";
    
    return 0;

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