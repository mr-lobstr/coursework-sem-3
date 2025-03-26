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

struct NotEnoughRights
    : public ClientError
{
    NotEnoughRights(std::string const& message)
        : ClientError(
            "not enough rights: " + message,
            http::status::forbidden
        )
    {}

    NotEnoughRights(boost::format const& fmt)
        : NotEnoughRights(fmt.str())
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

    Conflict(boost::format const& fmt)
        : Conflict(fmt.str())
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

template <class T = std::string>
auto get(nlohmann::json const& j, std::string const& name) {
    try {
        return j.at(name).get<T>();
    } catch (nlohmann::json::out_of_range) {
        throw std::out_of_range(
            ("значение с ключом '%s' не найдено"_fmt % name).str()
        );
    } catch (nlohmann::json::type_error const& e) {
        throw runtime_error(
            ("for '%s': %s"_fmt % name % e.what()).str()
        );
    }
}

template <class T = std::string>
auto getOr(nlohmann::json const& j, std::string const& name, T const& other) {
    try {
        return j.at(name).get<T>();
    } catch (nlohmann::json::out_of_range) {
        return other;
    } catch (nlohmann::json::type_error const& e) {
        throw runtime_error(
            ("for '%s': %s"_fmt % name % e.what()).str()
        );
    }
}

template <class T = std::string>
auto get(pqxx::result::reference const& row, std::string const& name) {
    try {
        return row.at(name).as<T>();
    } catch (std::out_of_range) {
        throw std::out_of_range(
            ("столбец '%s' не найден"_fmt % name).str()
        );
    }
}

template <class T = std::string>
auto get(pqxx::result const& res, std::string const& name) {
    if (res.size() != 1) {
        throw std::runtime_error(
            ("ожидалась 1 строка, а не %d"_fmt % res.size()).str()
        );
    }

    return get<T>(res.front(), name);
}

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
            auto jConfig = json::parse(configIn);

            return {
                get(jConfig, "database"),
                get(jConfig, "user"),
                get(jConfig, "password"),
                get(jConfig, "host"),
                get<int>(jConfig, "port")
            };
        }
    };

    class Role {
    public:
        using Id = int;
    
    private:
        map<std::string, Id>::const_iterator it{};
    
    private:
        explicit
        Role(string name) {
            auto [it_, succes] = rolesRegistry.try_emplace(move(name), -1);

            if (succes) {
                it = it_;
            }
        }

        explicit
        Role(decltype(it) it_)
            : it(it_)
        {}

    public:
        Role(Role&&) noexcept = default;
        Role(Role const&) noexcept = default;

        Role& operator=(Role&&) noexcept = default;
        Role& operator=(Role const&) noexcept = default;

        ~Role() noexcept = default;

        friend
        bool operator==(Role const& lhs, Role const& rhs) noexcept {
            return lhs.it == rhs.it;
        }

        friend
        bool operator!=(Role const& lhs, Role const& rhs) noexcept {
            return not (lhs == rhs);
        }

        Id id() const {
            if (it->second == -1) throw runtime_error(
                "id не был назначен"
            );

            return it->second;
        }

        string const& name() const {
            return it->first;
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

            if (res.size() != rolesRegistry.size()) {
                throw runtime_error("неверное количество зарегестрированных ролей");
            }

            for (auto const& row : res) {              
                auto [id, name] = row.as<int, string>();
                    
                try {
                    rolesRegistry.at(name) = id;
                } catch (out_of_range) {
                    throw runtime_error("неизвестное имя роли: " + name);
                };
            }
        }

        static
        void insertRoles(Transaction& transaction) {
            if (rolesRegistry.empty()) {
                throw runtime_error("нет зарегистрированных ролей");
            }
            
            string query = "INSERT INTO roles (name) VALUES ";

            for (auto& [name, _] : rolesRegistry) {
                query += " ('" + name + "'),";
            }
            
            query.back() = ';';
            transaction.exec(query);
        }

    public:
        static
        Role fromId(Id id) {
            auto it = find_if(rolesRegistry.cbegin(), rolesRegistry.cend(), [&] (auto pr) {
                return pr.second == id;
            });

            if (it != rolesRegistry.cend()) {
                return Role(it);
            }

            throw runtime_error("не зарегистрированно роли с id = " + to_string(id));
        }
    
    private:
        static std::map<std::string, Id> rolesRegistry;
            
    public:
        static Role admin;
        static Role teacher;
        static Role student;
    };

    map<string, Role::Id> Role::rolesRegistry{};
    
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
        Logic& operator=(Logic const&) = delete;
        Logic& operator=(Logic&&) = delete;

        friend class std::optional<Logic>;

        explicit
        Logic(Config const& config)
            : config_(config)
            , connection_(
                [&] {
                    return (
                        "dbname=%s user=%s password=%s host=%s port=%d"_fmt
                        % config.database
                        % config.user
                        % config.password
                        % config.host
                        % config.port
                    ).str();
                }()
            )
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
            } catch (exception const& e) {
                cerr << e.what() << endl;
                throw InternalServerError("");
            }
        }
    };
    
    class Queries {
        std::map<std::string, std::string> queries_{};
        mutable std::vector<std::string> others_{};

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

        std::string const& getOr(std::string const& name, std::string const& other) const {
            if (has(name)) {
                return queries_.at(name);
            }

            others_.push_back(other);
            return others_.back();
        }

        bool has(std::string const& name) const noexcept {
            return queries_.find(name) != queries_.end();
        }

        bool empty() const noexcept {
            return queries_.empty();
        }
    };

    #define DEF_HANDLER(handlerName)\
    static \
    std::string handlerName(Parameters const& params, Request const& request, Transaction& txn)

    pqxx::result::reference getRow(pqxx::result const& res) {
        if (res.size() != 1) {
            throw std::runtime_error(
                ("ожидалась 1 строка, а не %d"_fmt % res.size()).str()
            );
        }

        return res.front();
    }

    class User {
        using Id = int;

    private:
        Id id{};
        Role::Id role_id{};

        std::string surname{};
        std::string name{};
        std::string middle_name{};

        std::string login{};
        std::string password_hash{};
        std::string salt{};

        bool changed_password{};

    private:
        void checkPassword(string const& password) const {
            if (hash(password, salt) != password_hash) {
                throw Unauthorized("неверный пароль пользователя");
            }
        }

        void resetPassword(string const& newPassword) {
            salt = genSalt();
            password_hash = hash(newPassword, salt);
        }
    
    public:
        #define GET(field) field(get<decltype(field)>(ref, #field))

        explicit
        User(pqxx::result::reference const& ref)
            : GET(id)
            , GET(role_id)
            , GET(surname)
            , GET(name)
            , GET(middle_name)
            , GET(login)
            , GET(password_hash)
            , GET(salt)
            , GET(changed_password)
        {}

        #undef GET

        explicit
        User(pqxx::result const& res)
            : User(getRow(res))
        {}

        #define SET(field) field(get<decltype(field)>(j, #field))
        #define SET_OR(field, other) field(getOr<decltype(field)>(j, #field, other))
        
        explicit
        User(nlohmann::json const& j)
            : SET_OR(id, -1)
            , SET(role_id)
            , SET(surname)
            , SET(name)
            , SET(middle_name)
            , SET(login)
            , SET_OR(password_hash, "")
            , SET_OR(salt, "")
            , SET_OR(changed_password, true)
        {}

        #undef SET_OR
        #undef SET


        Role role() const {
            return Role::fromId(role_id);
        }

        #define SET(field) {#field, field}

        nlohmann::json toJson() const {
            return json {
                SET(id),
                SET(role_id),
                SET(surname),
                SET(name),
                SET(middle_name),
                SET(login),
                SET(password_hash),
                SET(salt),
                SET(changed_password)
            };
        }

        #undef SET

        struct IMyself {
            Id id;

            IMyself(Id id_): id(id_) {}
        };

        using SubjectWithRights = std::variant<Role, IMyself>;

        void authorize(std::initializer_list<SubjectWithRights> subjects) const {
            for (auto& subject : subjects) {
                if (
                    auto i = subject.index();
                    i == 0 ? get<Role>(subject) == role()
                  : i == 1 ? get<IMyself>(subject).id == id
                  : false
                ) {
                    return;
                }
            }

            throw NotEnoughRights("for role '%s'"_fmt % role().name());
        }

    private:
        static
        User getById_(Id userId, Transaction& txn) {
            auto res = txn.exec_params("SELECT * FROM user_.get_by_id($1);", userId);

            if (res.empty()) {
                throw NotFound("user with id = %d"_fmt % userId);
            }

            return User(res);
        }

        static
        std::string hash(std::string const& password, std::string const& salt) {
            return (
                "%x"_fmt % std::hash<string>{}(salt + password)
            ).str();

        }

        static
        std::string genSalt() {
            return "1234567";
        }

    public:
        static
        User authentication(Request const& request, Transaction& txn) {
            auto [login_, password] = [&] {
                try {
                    return make_pair(
                        request.at("X-User-Login"),
                        request.at("X-User-Password")
                    );
                } catch (out_of_range) {
                    throw Unauthorized("не указан логин пользователя либо пароль");
                }
            }();

            auto res = txn.exec_params(
                "SELECT * FROM user_.get_by_login($1);",
                string(login_)
            );

            if (res.empty()) {
                throw NotFound("user with login = %s"_fmt % login_);
            }

            User user(res);
            user.checkPassword(password);
            return user;
        }

    public:
        DEF_HANDLER(auth) {
            return authentication(request, txn).toJson().dump();
        }

        DEF_HANDLER(getById) {
            auto userId = stoi(params.get("user_id"));
            auto requester = authentication(request, txn);

            requester.authorize({
                Role::admin, IMyself(userId)
            });

            if (requester.id == userId) {
                return requester.toJson().dump();
            }

            return getById_(userId, txn).toJson().dump();
        }

        DEF_HANDLER(changePassword) {
            auto userId = stoi(params.get("user_id"));
            auto requester = authentication(request, txn);

            requester.authorize({
                Role::admin, IMyself(userId)
            });

            auto isAdmin = requester.role() == Role::admin;
            auto user = getById_(userId, txn);

            if (isAdmin and user.changed_password) {
                throw NotEnoughRights("пользователь изменил пароль самостоятельно");
            }
            
            user.resetPassword(
                get(
                    json::parse(request.body()),
                    "new_password"
                )
            );

            txn.exec_params(
                "CALL user_.patch_password($1, $2, $3, $4);",
                userId,
                user.password_hash,
                user.salt,
                not isAdmin
            );

            return "";
        }
    
        DEF_HANDLER(getSome) {
            authentication(request, txn).authorize({
                Role::admin
            });

            Queries queries(request);

            auto res = [&] {
                return queries.empty()
                    ? txn.exec(
                        "SELECT * FROM user_.get();"
                    )
                    : txn.exec_params(
                        "SELECT * FROM user_.get_by_role($1);"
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

        DEF_HANDLER(post) {
            authentication(request, txn).authorize({
                Role::admin
            });
            
            auto j = json::parse(request.body());
            User user(j);
            user.resetPassword(get(j, "password"));

            try {
                auto id = get<User::Id>(
                    txn.exec_params(
                        "SELECT * FROM user_.post($1, $2, $3, $4, $5, $6, $7, $8);",
                        user.role_id,
                        user.surname,
                        user.name,
                        user.middle_name,
                        user.login,
                        user.password_hash,
                        user.salt,
                        true
                    ),
                    "id"
                );
                    
                return json{{"user_id", id}}.dump();

            } catch(pqxx::sql_error const& e) {
                if (e.sqlstate() == "23505") {
                    throw Conflict("пользователь с login = '%s' уже существует"_fmt % user.login);
                }

                if (e.sqlstate() == "23503") {
                    throw Conflict("не существует роли с id = %d"_fmt % user.role_id);
                } 

                throw;
            }
        }
        
        DEF_HANDLER(changeFullname) {
            authentication(request, txn).authorize({
                Role::admin
            });
            
            auto userId = stoi(params.get("user_id"));
            auto j = json::parse(request.body());

            txn.exec_params(
                "CALL user_.patch_fullname($1, $2, $3, $4);",
                userId,
                get(j, "surname"),
                get(j, "name"),
                get(j, "middle_name")
            );

            return "";
        }
    
        static
        void deleteUserDependencies(User const& user, Transaction& txn) {
            if (user.role() == Role::admin) {
                return;
            }

            if (user.role() == Role::student) {
                txn.exec_params("CALL user_.delete_student_dependencies($1);", user.id);
            } else {
                txn.exec_params("CALL user_.delete_teacher_dependencies($1);", user.id);
            }
        }
        
        DEF_HANDLER(changeRole) {
            authentication(request, txn).authorize({
                Role::admin
            });

            auto userId = stoi(params.get("user_id"));
            auto user = getById_(userId, txn);

            auto newRoleId = Role::fromId(
                get<Role::Id>(
                    json::parse(request.body()),
                    "new_role_id"
                )
            ).id();

            if (newRoleId != user.role_id) {
                deleteUserDependencies(user, txn);
                txn.exec_params("CALL user_.patch_role($1, $2);", user.id, newRoleId);
            }

            return "";
        }
    
        DEF_HANDLER(delete_) {
            authentication(request, txn).authorize({
                Role::admin
            });

            Queries queries(request);
            auto userId = stoi(params.get("user_id"));
            auto user = getById_(userId, txn);

            if (queries.getOr("cascade", "n") == "y") {
                deleteUserDependencies(user, txn);
            }

            try {
                txn.exec_params("CALL user_.delete($1);", user.id);
                return "";
            } catch(pqxx::sql_error const& e) {
                if (e.sqlstate() == "23503" and user.role() == Role::teacher) {
                    throw BadRequest(
                        "невозможно удалить преподавателя, "
                        "т.к. существуют связанные с ним групы и предметы"
                    );
                }

                if (e.sqlstate() == "23503" and user.role() == Role::student) {
                    throw BadRequest(
                        "невозможно удалить студента, "
                        "т.к. существуют связанные с ним тесты"
                    );
                }

                throw;
            }
        }
    };

    class Faculty {
    public:
        using Id = int;
    
    private:
        Id id = 0;
        std::string name{};

    private:
        #define GET(field) field(get<decltype(field)>(ref, #field))

        explicit
        Faculty(pqxx::result::reference const& ref)
            : GET(id)
            , GET(name)
        {}

        #undef GET

        explicit
        Faculty(pqxx::result const& res)
            : Faculty(getRow(res))
        {}
    
        json toJson() const {
            return {
                {"id", id},
                {"name", name}
            };
        }

    public:
        DEF_HANDLER(getSome) {
            User::authentication(request, txn).authorize({
                Role::admin
            });

            auto res = txn.exec("SELECT * FROM faculties_get();");
            json j{};

            for (auto const& row : res) {
                j.push_back(Faculty(row).toJson());
            }

            return j.dump();
        }

        DEF_HANDLER(post) {
            User::authentication(request, txn).authorize({
                Role::admin
            });

            auto name = get(
                json::parse(request.body()),
                "faculty_name"
            );

            try {
                auto id = get<Id>(
                    txn.exec_params(
                        "SELECT * FROM faculties_post($1)", name
                    ),
                    "id"
                );
    
                return json{{"id", id}}.dump();

            } catch(pqxx::sql_error const& e) {
                if (e.sqlstate() == "23505") {
                    throw Conflict("факультет с name = '%s' уже существует"_fmt % name);
                }

                throw;
            }
        }

        DEF_HANDLER(put) {
            User::authentication(request, txn).authorize({
                Role::admin
            });

            auto name = get(
                json::parse(request.body()),
                "new_faculty_name"
            );

            txn.exec_params(
                "CALL faculties_put($1, $2)",
                params.get("faculty_id"),
                name
            );
            
            return "";
        }

        DEF_HANDLER(delete_) {
            User::authentication(request, txn).authorize({
                Role::admin
            });

            txn.exec_params("CALL delete_faculty($1)", params.get("faculty_id"));
            
            return "";
        }
    };

    class Group {
        public:
            using Id = int;
        
        private:
            Id id = 0;
            std::string name{};
            Faculty::Id faculty_id = 0;
    
        private:
            #define GET(field) field(get<decltype(field)>(ref, #field))
    
            explicit
            Group(pqxx::result::reference const& ref)
                : GET(id)
                , GET(name)
                , GET(faculty_id)
            {}
    
            #undef GET
    
            explicit
            Group(pqxx::result const& res)
                : Group(getRow(res))
            {}
        
            json toJson() const {
                return {
                    {"id", id},
                    {"name", name},
                    {"faculty_id", faculty_id}
                };
            }
    
        public:
            DEF_HANDLER(getSome) {
                User::authentication(request, txn).authorize({
                    Role::admin
                });
    
                auto res = txn.exec("SELECT * FROM get_groups();");
                json j{};
    
                for (auto const& row : res) {
                    j.push_back(Group(row).toJson());
                }
    
                return j.dump();
            }
    
            DEF_HANDLER(post) {
                User::authentication(request, txn).authorize({
                    Role::admin
                });
    
                auto j = json::parse(request.body());
                auto name = get(j, "group_name");
                auto facultyId = get<Id>(j, "faculty_id"); 
    
                auto res = txn.exec_params("SELECT * FROM groups_ WHERE name = $1;", name);
    
                if (not res.empty()) {
                    throw Conflict("группа с name = '%s' уже существует"_fmt % name);
                }
    
                res = txn.exec_params("SELECT * FROM post_group($1, $2)", name, facultyId);
                auto id = get<Id>(res, "post_group");
    
                return json{{"id", id}}.dump();
            }
    
            DEF_HANDLER(put) {
                User::authentication(request, txn).authorize({
                    Role::admin
                });
    
                auto name = get(
                    json::parse(request.body()),
                    "new_group_name"
                );
    
                txn.exec_params("CALL put_group($1, $2)", params.get("group_id"), name);
                
                return "";
            }
    
            DEF_HANDLER(delete_) {
                User::authentication(request, txn).authorize({
                    Role::admin
                });
    
                txn.exec_params("CALL delete_group($1)", params.get("group_id"));
                
                return "";
            }

            DEF_HANDLER(getStudents) {
                User::authentication(request, txn).authorize({
                    Role::admin
                });

                auto res = txn.exec_params("CALL get_group_students($1)", params.get("group_id"));

                json j{};

                for (auto const& row : res) {
                    j.push_back(User(row).toJson());
                }

                return j.dump();
            }
    };

    class Subject {
        public:
            using Id = int;
        
        private:
            Id id = 0;
            std::string name{};
            std::string description{};
    
        private:
            #define GET(field) field(get<decltype(field)>(ref, #field))
    
            explicit
            Subject(pqxx::result::reference const& ref)
                : GET(id)
                , GET(name)
                , GET(description)
            {}
    
            #undef GET
    
            explicit
            Subject(pqxx::result const& res)
                : Subject(getRow(res))
            {}
        
            json toJson() const {
                return {
                    {"id", id},
                    {"name", name},
                    {"description", description}
                };
            }
    
        public:
            DEF_HANDLER(getSome) {
                User::authentication(request, txn).authorize({
                    Role::admin
                });
    
                auto res = txn.exec("SELECT * FROM get_subjects();");
                json j{};
    
                for (auto const& row : res) {
                    j.push_back(Subject(row).toJson());
                }
    
                return j.dump();
            }
    
            DEF_HANDLER(post) {
                User::authentication(request, txn).authorize({
                    Role::admin
                });
    
                auto j = json::parse(request.body());
                auto name = get(j, "subject_name");
                auto description = get(j, "description");
    
                auto res = txn.exec_params("SELECT * FROM subjects WHERE name = $1;", name);
    
                if (not res.empty()) {
                    throw Conflict("предмет с name = '%s' уже существует"_fmt % name);
                }
    
                res = txn.exec_params("SELECT * FROM post_subject($1, $2)", name, description);
                auto id = get<Id>(res, "post_subject");
    
                return json{{"id", id}}.dump();
            }
    
            DEF_HANDLER(put) {
                User::authentication(request, txn).authorize({
                    Role::admin
                });
    
                auto j = json::parse(request.body());
                auto newName = get(j, "new_subject_name");
                auto newDescription = get(j, "new_description");
    
                txn.exec_params(
                    "CALL put_subject($1, $2, $3)",
                    params.get("subject_id"),
                    newName,
                    newDescription
                );
                
                return "";
            }
    
            DEF_HANDLER(delete_) {
                User::authentication(request, txn).authorize({
                    Role::admin
                });
    
                txn.exec_params("CALL delete_subject($1)", params.get("subject_id"));
                
                return "";
            }
    };

    class GroupsSubject {
        Group::Id group_id = 0;
        Subject::Id subject_id = 0;
    
    private:
        #define GET(field) field(get<decltype(field)>(ref, #field))
    
        explicit
        GroupsSubject(pqxx::result::reference const& ref)
            : GET(group_id)
            , GET(subject_id)
        {}

        #undef GET

        explicit
        GroupsSubject(pqxx::result const& res)
            : GroupsSubject(getRow(res))
        {}

        json toJson() const {
            return {
                {"group_id", group_id},
                {"subject_id", subject_id}
            };
        }

    public:
        DEF_HANDLER(post) {
            User::authentication(request, txn).authorize({
                Role::admin
            });

            auto j = json::parse(request.body());
            auto groupId = get<int>(j, "group_id");
            auto subjectId = get<int>(j, "subject_id");

            auto res = txn.exec_params("SELECT * FROM post_group_subject($1, $2)", groupId, subjectId);
            auto id = get<int>(res, "post_group_subject");

            return json{{"id", id}}.dump();
        }

        DEF_HANDLER(delete_) {
            User::authentication(request, txn).authorize({
                Role::admin
            });

            txn.exec_params("CALL delete_group_subject($1)", params.get("gs_id"));

            return "";
        }

        DEF_HANDLER(getSome) {
            User::authentication(request, txn).authorize({
                Role::admin
            });

            Queries queries(request);

            auto res = txn.exec_params(
                "SELECT * FROM get_group_subject($1, $2)",
                stoi(queries.getOr("group_id", "0")),
                stoi(queries.getOr("subject_id", "0"))
            );

            json j{};
    
            for (auto const& row : res) {
                j.push_back(GroupsSubject(row).toJson());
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
                AppLogic::User::auth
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
                AppLogic::User::getById
            },
            {
                verb::put,
                AppLogic::User::changeFullname
            },
            {
                verb::delete_,
                AppLogic::User::delete_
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
        regex("/users/(\\d+)/fullname"),
        {
            "user_id"
        },
        {
            {
                verb::patch,
                AppLogic::User::changeFullname
            }
        }
    )
    .setHandlers(
        regex("/users/(\\d+)/role"),
        {
            "user_id"
        },
        {
            {
                verb::patch,
                AppLogic::User::changeRole
            }
        }
    )
    .setHandlers(
        "/users",
        {
            {
                verb::get,
                AppLogic::User::getSome
            },
            {
                verb::post,
                AppLogic::User::post
            }
        }
    )
    .setHandlers(
        "/faculties",
        {
            {
                verb::get,
                AppLogic::Faculty::getSome
            },
            {
                verb::post,
                AppLogic::Faculty::post
            }
        }
    )
    .setHandlers(
        regex("/faculties/(\\d+)"),
        {
            "faculty_id"
        },
        {
            {
                verb::put,
                AppLogic::Faculty::put
            },
            {
                verb::delete_,
                AppLogic::Faculty::delete_
            }
        }
    )
    .setHandlers(
        regex("/groups/(\\d+)"),
        {
            "group_id"
        },
        {
            {
                verb::put,
                AppLogic::Group::put
            },
            {
                verb::delete_,
                AppLogic::Group::delete_
            }
        }
    )
    .setHandlers(
        "/groups",
        {
            {
                verb::get,
                AppLogic::Group::getSome
            },
            {
                verb::post,
                AppLogic::Group::post
            }
        }
    )
    .setHandlers(
        regex("/groups/(\\d+)/students"),
        {
            "group_id"
        },
        {
            {
                verb::put,
                AppLogic::Group::getStudents
            }
        }
    )
    .setHandlers(
        regex("/subjects/(\\d+)"),
        {
            "subject_id"
        },
        {
            {
                verb::put,
                AppLogic::Subject::put
            },
            {
                verb::delete_,
                AppLogic::Subject::delete_
            }
        }
    )
    .setHandlers(
        "/subjects",
        {
            {
                verb::get,
                AppLogic::Subject::getSome
            },
            {
                verb::post,
                AppLogic::Subject::post
            }
        }
    )
    .setHandlers(
        regex("/groups_subjects/(\\d+)"),
        {
            "gs_id"
        },
        {
            {
                verb::delete_,
                AppLogic::GroupsSubject::post
            }
        }
    )
    .setHandlers(
        "/groups_subjects",
        {
            {
                verb::get,
                AppLogic::GroupsSubject::getSome
            },
            {
                verb::post,
                AppLogic::GroupsSubject::post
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
    } catch (exception const& e) {
        cout << "aaaaaaa^ " << e.what();
    }

    return EXIT_SUCCESS;
}