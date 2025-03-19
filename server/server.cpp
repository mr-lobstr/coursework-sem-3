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

namespace AppLogic
{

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

    ClientError(boost::format const& fmt, http::status statusCode)
        : ClientError(fmt.str(), statusCode)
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

    ServerError(boost::format const& fmt, http::status statusCode)
        : ServerError(fmt.str(), statusCode)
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

    BadRequest(boost::format const& fmt)
        : BadRequest(fmt.str())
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

    Unauthorized(boost::format const& fmt)
        : Unauthorized(fmt.str())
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

    Forbidden(boost::format const& fmt)
        : Forbidden(fmt.str())
    {}
};

struct NotFound
    : public ClientError
{
    NotFound(std::string const& resource)
        : ClientError(
            "resource '%s' was not found"_fmt % resource,
            http::status::not_found
        )
    {}

    NotFound(boost::format const& fmt)
        : NotFound(fmt.str())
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

    using Transaction = pqxx::work;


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
        pqxx::result getRoles(Transaction& transaction) {
            return transaction.exec("SELECT * FROM roles;");
        }

        static
        void setRolesId(Transaction& transaction) {
            auto res = getRoles(transaction);

            if (res.size() != rolesRegistry.size()) throw runtime_error(
                "неверное количество зарегестрированных ролей"
            );

            for (auto const& row : res) {              
                auto [id, name] = row.as<int, string>();
                    
                try {
                    rolesRegistry.at(name)->id_ = id;
                } catch (out_of_range) {
                    throw runtime_error("неизвестное имя роли: " + name);
                };
            }
        }

        static
        void insertRoles(Transaction& transaction) {
            if (rolesRegistry.empty()) throw runtime_error(
                "нет зарегистрированных ролей"
            );
            
            string query = "INSERT INTO roles (name) VALUES ";

            for (auto& [name, _] : rolesRegistry) {
                query += " ('" + name + "'),";
            }
            
            query.back() = ';';
            transaction.exec(query);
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

    class Parameters {
        std::map<std::string, std::string> params_{};
        std::string resource_{};

    public:
        using Names = std::vector<std::string>;

    public:
        Parameters(std::string const& resource)
            : resource_(resource)
        {}

        Parameters(Names const& names, std::smatch const& match)
            : resource_(match[0].str())
        {
            if (match.size() - 1 != names.size()) throw runtime_error(
                "неверное количество имён параметров для " + resource_
            );

            for (size_t i = 1; i < match.size(); ++i) {
                params_[names[i-1]] = match[i].str();
            }
        }

        std::string const& resource() const noexcept {
            return resource_;
        }

        std::string const& get(std::string const& name) const {
            try {
                return params_.at(name);
            } catch (out_of_range) {
                throw runtime_error("параметр \'" + name + "\' не найден");
            }
        }
    };

    using Request = http::request<http::string_body>;
    using Handler = std::function<
        std::string(Parameters const&, Request const&, Transaction&)
    >;

    
    class Logic {
        Config config_;
        pqxx::connection connection_;

    private:
        static
        std::string connectOptions(Config const& config) {
            return (
                "dbname=%s user=%s password=%s host=%s port=%d"_fmt
                % config.database
                % config.user
                % config.password
                % config.host
                % config.port
            ).str();
        }

    private:
        Logic& operator=(Logic const&) = delete;
        Logic& operator=(Logic&&) = delete;

        friend class std::optional<Logic>;

        explicit
        Logic(Config config)
            : config_(move(config))
            , connection_(connectOptions(config_))
        {
            Transaction txn(connection_);
            
            if (Role::getRoles(txn).empty()) {
                Role::insertRoles(txn);
            }
        
            Role::setRolesId(txn);
            txn.commit();
        }
    
    public:
        pqxx::connection& connection() noexcept {
            return connection_;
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

    class HandlerManager {
        using Self = HandlerManager;

        using PNames = Parameters::Names;
        using Method = http::verb;    
        using Handlers = std::map<Method, Handler>;

        struct DataForRegex {
            PNames pNames{};
            Handlers handlers{};
        };
    
        struct RegexResources {
            std::regex pattern{};
            DataForRegex data{};
        };

        struct DataForCall {
            Handlers const& handlers;
            Parameters params;
            Method method;
        };
    
    private:
        std::map<std::string, Handlers> resources_{};
        std::vector<RegexResources> regexResources_{};

    private:
        DataForCall getDataForCall(Request const& request) const {
            auto method = request.method();
            auto resource = url(request.target()).path();

            try {
                return {
                    resources_.at(resource),
                    Parameters(resource),
                    method
                };
            } catch (out_of_range) {}

            for (auto const& [pattern, data] : regexResources_) {            
                if (smatch match; regex_match(resource, match, pattern)) {
                    return {
                        data.handlers,
                        Parameters(data.pNames, match),
                        method
                    };
                }
            }

            throw NotFound(resource);
        }
    
        Handler const& getHandler(DataForCall const& data) const {
            auto& [handlers, params, method] = data;

            try {
                return handlers.at(method);
            } catch (out_of_range) {
                throw MethodNotAllowed(method, params.resource());
            }
        }
    
    public:
        Self& setHandlers(std::string resource, Handlers handlers) {
            resources_[move(resource)] = move(handlers);
            return *this;
        }
    
        Self& setHandlers(std::regex resource, PNames pNames, Handlers handlers) {
            regexResources_.push_back({
                move(resource),
                {
                    move(pNames),
                    move(handlers)
                }
            });
    
            return *this;
        }
    
        std::string handle(Request const& request) const {
            try {
                auto data = getDataForCall(request);
                auto& handler = getHandler(data);
                
                Transaction txn(Logic::get().connection());
                auto res = handler(data.params, request, txn);
                txn.commit();
                return res;

            } catch(HttpException const& e) {
                throw e;
            } catch (runtime_error const& e) {
                cerr << e.what() << endl;
                throw InternalServerError("");
            }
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
                throw Unauthorized("неверный пароль пользователя");
            }
        }
    
    public:
        #define SET(field) field(ref[#field].as<decltype(field)>())

        User(pqxx::result::reference const& ref)
            : SET(id)
            , SET(role_id)
            , SET(last_name)
            , SET(first_name)
            , SET(middle_name)
            , SET(email)
            , SET(login)
            , SET(password_hash)
            , SET(salt)
            , SET(is_first_password)
        {}

        #undef SET

        User(Request const& request, Transaction& txn)
            : User(getUserByLogin(request, txn))
        {
            try {
                checkPassword(request.at("X-User-Password"));
            } catch (out_of_range) {
                throw Unauthorized("не указан пароль пользователя");
            }
        }

        User(Id id_, Transaction& txn)
            :User(getUserById(id_, txn))
        {}

        #define SET(field) field(j[#field].get<decltype(field)>())
        
        User(nlohmann::json const& j)
            : SET(id)
            , SET(role_id)
            , SET(last_name)
            , SET(first_name)
            , SET(middle_name)
            , SET(email)
            , SET(login)
            , SET(password_hash)
            , SET(salt)
            , SET(is_first_password)
        {}

        #undef SET

        Role const& role() const {
            return Role::fromId(role_id);
        }

        #define SET(field) {#field, field}

        nlohmann::json toJson() const {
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
        }

        #undef SET

    private:
        static
        pqxx::result::reference getUserByLogin(Request const& request, Transaction& txn) {
            try {
                string login_ = request.at("X-User-Login");
                auto res = txn.exec_params("SELECT * FROM get_user_by_login2($1);", login_);

                if (res.empty()) {
                    throw NotFound("user with login = %s"_fmt % login_);
                }

                return res.front();
            } catch (out_of_range) {
                throw Unauthorized("не указан логин пользователя");
            }
        }

        static
        pqxx::result::reference getUserById(Id id_, Transaction& txn) {
            auto res = txn.exec_params("SELECT * FROM get_user_by_id($1);", id_);

            if (res.empty()) {
                throw NotFound("user with id = %d"_fmt % id_);
            }

            return res.front();
        }

        static
        std::string getPasswordHash(std::string const& password, std::string const& salt) {
            return (
                "%x"_fmt % hash<string>{}(salt + password)
            ).str();

        }

        static
        std::string genSalt() {
            return "1234567";
        }
        
    public:
        static
        std::string authentication(Parameters const& _, Request const& request, Transaction& txn) {
            return to_string(User(request, txn).id);
        }

        static
        std::string getUser(Parameters const& params, Request const& request, Transaction& txn) {
            auto userId = stoi(params.get("user_id"));
            User client(request, txn);

            if (client.id == userId) {
                return client.toJson().dump();
            }

            if (client.role() == Role::admin) {
                return User(userId, txn).toJson().dump();
            }

            throw Forbidden(
                "пользователь должен быть администратором либо владельцем id"
            );
        }

        static
        std::string changePassword(Parameters const& params, Request const& request, Transaction& txn) {
            auto userId = stoi(params.get("user_id"));
            User client(request, txn);
            
            auto newPassword = json::parse(request.body())["new_password"].get<string>();
            auto newSalt = genSalt();
            auto newPasswordHash = getPasswordHash(newPassword, newSalt);

            auto changeQuery = [&] (bool adminAction) {
                txn.exec_params(
                    "CALL change_password($1, $2, $3, $4);",
                    newPasswordHash,
                    newSalt,
                    adminAction,
                    userId
                );
            };

            if (client.id == userId) {
                changeQuery(false);
                return "";
            }

            if (client.role() == Role::admin) {
                if (not client.is_first_password) {
                    throw Forbidden("пользователь изменил пароль самостоятельно");
                }

                changeQuery(true);
                return "";
            }

            throw Forbidden(
                "пользователь должен быть администратором либо владельцем id"
            );
        }
    };

    class Queries {
        std::map<std::string, std::string> queries_{};

    public:
        Queries(Request const& request) {
            url url_(request.target());

            for (auto const& [name, value, _]: url_.encoded_params()) {
                queries_[string(name)] = value;
            }
        }

        std::string const& get(std::string const& name) const {
            try {
                return queries_.at(name);
            } catch (out_of_range) {
                throw BadRequest("параметра url с именем '%s' не найдено"_fmt % name);
            }
        }

        bool empty() const noexcept {
            return queries_.empty();
        }
    };

    class Admin
        : private User
    {
    public:
        Admin(Request const& request, Transaction& txn)
            : User(request, txn)
        {
            if (role() != Role::admin) {
                throw Unauthorized("пользователь должен быть администратором");
            }
        }

        static
        std::string getUsers(Parameters const& _, Request const& request, Transaction& txn) {
            Admin client(request, txn);
            Queries queries(request);

            auto res = [&] {
                return queries.empty()
                    ? txn.exec("SELECT * FROM get_users();")
                    : txn.exec_params(
                        "SELECT * FROM get_users_by_role($1);"
                        , Role::fromId(
                            stoi(queries.get("role_id"))
                        ).id()
                    );
            }();

            json j{};

            for (auto const& row : res) {
                j.push_back(User(row).toJson());
            }

            return j.dump();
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

AppLogic::HandlerManager handleManager{};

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
                AppLogic::User::getUser
            }
        }
    )
    .setHandlers(
        regex("/users/(\\d+)/password"),
        {
            "user_id"
        },
        {
            {
                verb::patch,
                AppLogic::User::changePassword
            }
        }
    )
    .setHandlers(
        "/users",
        {
            {
                verb::get,
                AppLogic::Admin::getUsers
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
        res.set(field::content_type, "application/json");
        res.keep_alive(req.keep_alive());
        res.body() = body;
        res.prepare_payload();

        return res;
    };

    cout << req.body() << endl;

    try {
        return response_template(
            status::ok,
            handleManager.handle(req)
        );
    } catch (AppLogic::HttpException const& e) {
        cerr << e.what() << endl;
        return response_template(
            e.statusCode(), 
            json{{"error", e.what()}}.dump()
        );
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

    try {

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

    } catch (boost::system::system_error const& e) {
        cout << e.what() << endl;
    } catch (...) {
        cout << "aaaaaaa";
    }

    return EXIT_SUCCESS;
}