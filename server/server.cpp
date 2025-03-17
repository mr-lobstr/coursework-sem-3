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
#include <tuple>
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
using boost::urls::url;


boost::format operator""_fmt(char const* cStr, std::size_t size) {
    return boost::format(string(cStr, size));
}

class HttpException
    : public std::exception
{
    http::status statusCode_;
    std::string message_;

public:
    HttpException(std::string const& message, http::status statusCode, int codesSeries)
        : statusCode_(statusCode)
        , message_(message)
    {
        auto code = static_cast<int>(statusCode_);

        if (auto diff = code - codesSeries; diff < 0 or diff >= 100) {
            throw runtime_error(
                (
                    "код ошибки %d не соответствует серии %d"_fmt
                    % code
                    % codesSeries
                ).str()
            );
        }
    }
    
    char const* what() const noexcept override {
        return message_.c_str();
    }
    
    http::status statusCode() const noexcept {
        return statusCode_;
    }
};

struct ClientError
    : public HttpException
{
    ClientError(std::string const& message, http::status statusCode)
        : HttpException(
            "client error: " + message,
            statusCode,
            400
        )
    {}
};


struct ServerError
    : public HttpException
{
    ServerError(std::string const& message, http::status statusCode)
        : HttpException(
            "server error: " + message,
            statusCode,
            500
        )
    {}
};


struct BadRequest
    : public ClientError
{
    BadRequest(std::string const& message)
        : ClientError(
            "bad request: " + message,
            http::status::bad_request
        )
    {}
};


struct Unauthorized
    : public ClientError
{
    Unauthorized(std::string const& message)
        : ClientError(
            "authorization required: " + message,
            http::status::unauthorized
        )
    {}
};

struct Forbidden
    : public ClientError
{
    Forbidden(std::string const& message)
        : ClientError(
            "not enough rights: " + message,
            http::status::forbidden
        )
    {}
};

struct NotFound
    : public ClientError
{
    NotFound(std::string const& resource)
        : ClientError(
            (
                "resource \"%s\" was not found"_fmt
                % resource
            ).str(),
            http::status::not_found
        )
    {}
};


struct MethodNotAllowed
    : public ClientError
{
    MethodNotAllowed(http::verb method, std::string const& resource)
        : ClientError(
            (
                "the request method %s is not standard for this resource: \"%s\""_fmt
                % to_string(method)
                % resource
            ).str(),
            http::status::method_not_allowed
        )
    {}
};

struct Conflict
    : public ClientError
{
    Conflict(std::string const& conflict)
        : ClientError(
            "conflict has arisen: " + conflict,
            http::status::conflict
        )
    {}
};

struct InternalServerError
    : public ServerError
{
    InternalServerError(std::string const& error)
        : ServerError(
            "internal server error: " + error,
            http::status::internal_server_error
        )
    {}
};


class HandlerManager {
    using Self = HandlerManager;

public:
    using Request = http::request<http::string_body>;
    using Params = std::map<std::string, std::string>;
    using Handler = std::function<std::string(Request, Params)>;

private:
    using Method = http::verb;
    using MethodsMap = std::map<Method, Handler>;
    using ParamsNames = std::vector<std::string>;

    struct DataForRegexHandler {
        std::regex resource{};
        ParamsNames pNames{};
        MethodsMap methodsMap{};
    };

private:
    std::map<std::string, MethodsMap> resourcesMap{};
    std::vector<DataForRegexHandler> dataForRegexHandlers{};

private:
    Params getParams(std::smatch const& match, ParamsNames const& pNames) const {
        Params params {
            {"resource", match[0].str()}
        };
    
        for (size_t i = 1; i < match.size(); ++i) {
            params[pNames[i-1]] = match[i].str();
        }

        return params;
    }

    std::string match_(Request request) const {
        auto method = request.method();
        auto resource = url(request.target()).path();

        auto const handlerCall = [&] (auto methodsMap, Params params) {
            try {
                return methodsMap.at(method)(
                    move(request),
                    move(params)
                );
            } catch (out_of_range) {
                throw MethodNotAllowed(method, resource);
            }
        };

        try {
            return handlerCall(resourcesMap.at(resource), {});
        } catch (out_of_range) {}

        for (auto const& data : dataForRegexHandlers) {            
            if (smatch match; regex_match(resource, match, data.resource)) {
                return handlerCall(
                    data.methodsMap,
                    getParams(match, data.pNames)
                );
            }
        }

        throw NotFound(resource);
    }

public:
    Self& setHandlers(std::string resource, MethodsMap methodsMap) {
        resourcesMap[move(resource)] = move(methodsMap);
        return *this;
    }

    Self& setHandlers(std::regex resource, ParamsNames pNames, MethodsMap methodsMap) {
        dataForRegexHandlers.push_back({
            move(resource),
            move(pNames),
            move(methodsMap)
        });

        return *this;
    }

    std::string match(Request request) const {
        try {
            return match_(move(request));
        } catch(HttpException const& e) {
            throw e;
        } catch (exception const& e) {
            throw InternalServerError(e.what());
        }
    }
};

namespace AppLogic
{
    struct Config {
        std::string database{};
        std::string user{};
        std::string password{};
        std::string host{};
        int port{};
    
    public:
        static
        Config read(std::istream& configIn) {
            auto jsonConfig = json::parse(configIn);

            #define GET(field) .field = jsonConfig[#field].get<decltype(field)>()

            return {
                GET(database),
                GET(user),
                GET(password),
                GET(host),
                GET(port),
            };

            #undef GET
        }
    };


    class DatabaseSession {
        pqxx::connection connection_;
        pqxx::work work_;
    
    private:
        static
        std::string getOptions(Config const& config) {
            return (
                "dbname=%s user=%s password=%s host=%s port=%d"_fmt
                % config.database
                % config.user
                % config.password
                % config.host
                % config.port
            ).str();
        }
    
    public:
        using Result = pqxx::result; 

    public:
        DatabaseSession(Config const& config)
            : connection_(getOptions(config))
            , work_(connection_)
        {}

        ~DatabaseSession() {
            work_.commit();
        }

        Result exec(std::string const& query) {
            return work_.exec(query);
        }

        Result exec(boost::format const& query) {
            return work_.exec(query.str());
        }
    };


    class Role {
    public:
        using Id = int;
    
    private:
        Id id_ = -1;
        std::string name_;
    
    private:
        Role(string name)
            : name_(move(name))
        {
            rolesRegistry[name_] = this;
        }

        Role& operator=(Role const&) = delete;
        Role& operator=(Role&&) = delete;

    public:
        ~Role() {
            rolesRegistry.erase(name_);
        }

        friend
        bool operator==(Role const& lhs, Role const& rhs) noexcept {
            return lhs.id() == lhs.id();
        }

        friend
        bool operator!=(Role const& lhs, Role const& rhs) noexcept {
            return not (lhs == rhs);
        }

        Id id() const {
            if (id_ == -1) throw runtime_error(
                "id не был назначен"
            );

            return id_;
        }

        string const& name() const {
            return name_;
        }
    
    private:
        friend class Logic;

        static
        DatabaseSession::Result getRoles(DatabaseSession& session) {
            return session.exec("SELECT * FROM roles;");
        }

        static
        void setRolesId(DatabaseSession& session) {
            for (auto const& row : getRoles(session)) {              
                auto [id, name] = row.as<int, string>();
                    
                try {
                    rolesRegistry.at(name)->id_ = id;
                } catch (out_of_range) {
                    throw runtime_error("неизвестное имя роли: " + name);
                };
            }
        }

        static
        void insertRoles(DatabaseSession& session) {
            if (rolesRegistry.empty()) throw runtime_error(
                "нет зарегистрированных ролей"
            );
            
            string query = "INSERT INTO roles (name) VALUES ";

            for (auto& [name, _] : rolesRegistry) {
                query += " ('" + name + "'),";
            }
            
            query.back() = ';';
            session.exec(query);
        }

    public:
        static
        Role const& fromId(Id id) {
            for (auto& [_, rolePtr] : rolesRegistry) {
                if (rolePtr->id_ == id) {
                    return *rolePtr;
                }
            }

            throw runtime_error(
                "не зарегистрированно роли с id = " + to_string(id)
            );
        }
    
    private:
        static std::map<std::string, Role*> rolesRegistry;
            
    public:
        static Role admin;
        static Role teacher;
        static Role student;
    };

    map<string, Role*> Role::rolesRegistry{};
    
    #define ROLE_REGISTRATION(name) AppLogic::Role AppLogic::Role::name(#name);

    ROLE_REGISTRATION(admin);
    ROLE_REGISTRATION(teacher);
    ROLE_REGISTRATION(student);


    class Logic {
        Config config_;
        DatabaseSession session_;

    private:
        Logic& operator=(Logic const&) = delete;
        Logic& operator=(Logic&&) = delete;

        friend class std::optional<Logic>;

        explicit
        Logic(Config config)
            : config_(move(config))
            , session_(config_)
        {
            if (Role::getRoles(session_).empty()) {
                Role::insertRoles(session_);
            }
        
            Role::setRolesId(session_);
        }
    
    public:
        DatabaseSession& dbSession() noexcept {
            return session_;
        }

        Config const& config() const noexcept {
            return config_;
        }
    
    private:
        static
        std::optional<Logic>& getOpt() {
            static std::optional<Logic> logic_{nullopt};
            return logic_;
        }

        struct PublicConstructorTag {};

    public:
        Logic(Config config, PublicConstructorTag _)
            : Logic(move(config))
        {}

        static
        Logic& start(Config config) {
            if (getOpt().has_value()) throw runtime_error(
                "start может быть вызван только один раз"
            );

            getOpt().emplace(config, PublicConstructorTag{});
            return *getOpt();
        }

        static
        Logic& get() {
            if (not getOpt().has_value()) throw runtime_error(
                "start не был вызван"
            );
            
            return *getOpt();
        }
    };

    struct User {
        using Id = int;
    
    public:
        Id id{};
        Role::Id role_id{};

        std::string last_name{};
        std::string first_name{};
        std::string middle_name{};

        std::string email{};
        std::string login{};
        std::string password_hash{};
        std::string salt{};

        bool is_first_password{};

    private:
        void checkPassword(string const& password) const {
            if (getPasswordHash(password, salt) != password_hash) {
                throw Unauthorized(
                    "неверный пароль пользователя"
                );
            }
        }

        nlohmann::json toJson() const {
            #define SET(field) {#field, field}

            return json {
                SET(id),
                SET(role_id),
                SET(last_name),
                SET(first_name),
                SET(middle_name),
                SET(email),
                SET(login),
                SET(password_hash),
                SET(salt),
                SET(is_first_password)
            };
            
            #undef SET
        }

    private:
        static
        std::string getPasswordHash(std::string const& password, std::string const& salt) {
            return (
                "%x"_fmt % hash<string>{}(salt + password)
            ).str();
        }

        static
        User fromResultRef(DatabaseSession::Result::reference const& ref) {
            #define GET(field) .field = ref[#field].as<decltype(field)>()
            
            return {
                GET(id),
                GET(role_id),
                GET(last_name),
                GET(first_name),
                GET(middle_name),
                GET(email),
                GET(login),
                GET(password_hash),
                GET(salt),
                GET(is_first_password)
            };

            #undef GET
        }

        static
        User getAndAuth(HandlerManager::Request const& request) {
            try {
                auto login_ = request.at("X-User-Login");
                auto password = request.at("X-User-Password");

                auto user = fromResultRef(
                    Logic::get().dbSession().exec(
                        "SELECT * FROM users WHERE login = '%s';"_fmt
                        % login_
                    ).front()
                );

                user.checkPassword(password);
                return user;
            } catch (out_of_range) {
                throw Unauthorized(
                    "в запросе не указан логин пользователя, либо пароль"
                );
            }
        }
        
    public:
        static
        std::string authentication(HandlerManager::Request request, HandlerManager::Params _) {
            return to_string(getAndAuth(request).id);
        }

        static
        std::string getUserInfo(HandlerManager::Request request, HandlerManager::Params params) {
            auto userId = stoi(params["user_id"]);
            auto client = getAndAuth(request);

            if (client.id == userId) {
                return client.toJson().dump();
            }

            if (Role::fromId(client.role_id) == Role::admin) {
                auto res = Logic::get().dbSession().exec(
                    "SELECT * FROM users WHERE id = '%s';"_fmt
                    % userId
                );

                if (not res.empty()) {
                    return fromResultRef(res.front()).toJson().dump();
                }

                throw NotFound(params["resource"]);
            }

            throw Forbidden(
                "для выполнения данного запроса, пользователь должен быть администратором,"
                "либо запрашивать информацию о самом себе"
            );
        }
    };
}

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

    handleManager
    .setHandlers(
        "/auth",
        {
            {
                verb::post,
                AppLogic::User::authentication
            }
        }
    )
    .setHandlers(
        regex("/users/(\\d+)"),
        {
            "user_id"
        },
        {
            {
                verb::get,
                AppLogic::User::getUserInfo
            }
        }
    );

}

http::message_generator handle_request(http::request<http::string_body>&& req) {
    using Response = http::response<http::string_body>;
    using http::status;
    using http::field;

    auto const response_template = [
        version = req.version(),
        keepAlive = req.keep_alive()
    ] (
        status status_,
        std::string const& body
    ) {
        Response res{status_, version};

        res.set(field::server, BOOST_BEAST_VERSION_STRING);
        res.set(field::content_type, "text/plain");
        res.keep_alive(keepAlive);
        res.body() = body;
        res.prepare_payload();

        return res;
    };

    cout << req.body() << endl;

    try {
        return response_template(
            status::ok,
            handleManager.match(req)
        );
    } catch (HttpException const& e) {
        cerr << e.what() << endl;
        return response_template(e.statusCode(), e.what());
    }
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
    AppLogic::Logic::start(AppLogic::Config::read(config));

    cout << AppLogic::Role::admin.id() << " "
         << AppLogic::Role::student.id() << " "
         << AppLogic::Role::teacher.id() << " ";
    
    // cout << ("%x"_fmt % hash<string>{}("1234"s + "1234"s)).str() << endl;
    
        //  return 0;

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