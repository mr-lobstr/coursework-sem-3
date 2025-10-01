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
using namespace chrono;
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
    using Id = int;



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
    } catch (pqxx::undefined_column) {
        throw std::out_of_range(
            ("столбец '%s' не найден"_fmt % name).str()
        );
    }
}

template <class T = std::string>
auto getOr(pqxx::result::reference const& row, std::string const& name, T const& other) {
    try {
        return row.at(name).as<T>();
    } catch (pqxx::argument_error) {
        return other;
    } catch (pqxx::conversion_error) {
        return other;
    }
}

template <class Container, class T>
bool has(Container const& c, T const& value) {
    return find(c.begin(), c.end(), value) != c.end();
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
    using Timestamp = std::chrono::system_clock::time_point;


    Timestamp parseTimestamp(std::string const& str) {
        istringstream ss(str);
        tm t{};
        ss >> get_time(&t, "%Y-%m-%d %H:%M:%S");
    
        if (ss.fail()) {
            throw std::runtime_error{"failed to parse time string"};
        }
    
        std::time_t tt = mktime(&t); 
        if (tt == -1) {
            throw std::runtime_error{"mktime/timegm failed"};
        }
    
        return std::chrono::system_clock::from_time_t(tt);
    }

    std::string strTime(Timestamp const& time) {
        time_t tt = chrono::system_clock::to_time_t(time);

        if (tm* ptm = localtime(&tt); ptm) {
            return (
                stringstream{} << put_time(ptm, "%Y-%m-%d %H:%M:%S")
            ).str();
        }

        throw std::runtime_error("localtime failed");
    }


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


    template <class D, class Impl>
    class DEnum {
    protected:        
        using Opt_ = std::optional<Impl>;
        using Registry_ = std::map<std::string, Opt_>;
        using It_ = typename Registry_::iterator;

    protected:
        It_ it_{};

    protected:
        explicit
        DEnum(std::string name)
            : it_(
                registry().try_emplace(
                    std::move(name),
                    std::nullopt
                ).first
            )
        {}

        explicit
        DEnum(It_ it)
            : it_(it)
        {}

        std::string const& name() const noexcept {
            return it_->first;
        }

        Opt_& opt() const noexcept {
            return it_->second;
        }

        Impl const& getElem() const {
            if (opt().has_value()) {
                return *opt();
            }

            throw std::runtime_error("element '" + name() + "' not registered yet");
        }
    
    protected:
        static
        Registry_& registry() noexcept {
            return D::registry_;
        }

        template <typename... Ts>
        static
        void init(std::string const& name, Ts&&... ts) {
            at(name).opt().emplace(
                std::forward<Ts>(ts)...
            );
        }

        static
        D at(std::string const& name) {
            if (auto it = registry().find(name); it != registry().end()) {
                return {it};
            }
            
            throw runtime_error("unknown element's name: '" + name + "'");
        }

        friend
        bool operator==(DEnum const& lhs, DEnum const& rhs) noexcept {
            return lhs.it_ == rhs.it_;
        }

        friend
        bool operator!=(DEnum const& lhs, DEnum const& rhs) noexcept {
            return not (lhs == rhs);
        }        
    };

    
    template <class Elem>
    class EnumFromTable
        : public DEnum<EnumFromTable<Elem>, Elem>
    {
        using Self_ = EnumFromTable;
        using Base = DEnum<Self_, Elem>;
        
        friend Base;

        using Base::init;
        using Base::getElem;
        using Base::registry;
    
    public:
        using Registry = typename Base::Registry_;    
        using Base::name;

    public:
        EnumFromTable(typename Base::It_ it)
            : Base(it)
        {}

        EnumFromTable(Base base)
            : Base(base)
        {}

        explicit
        EnumFromTable(std::string const& name)
            : Base(name)
        {}

        static
        void initialize(std::string const& tableName, Transaction& txn) {
            if (getElems(tableName, txn).empty()) {
                insertIntoTable(tableName, txn);
            }

            elemsInit(tableName, txn);
        }

        Id id() const {
            return getElem().id;
        }

        static
        Self_ fromId(Id id) {
            auto it = find_if(
                registry().begin(),
                registry().end(),
                [&] (auto& pr) {
                    auto& [name, opt] = pr;

                    if (not opt.has_value()) {
                        throw std::runtime_error("element '" + name + "' not registered yet");
                    }

                    return opt->id == id;
                }
            );

            if (it != registry().end()) {
                return {it};
            }

            throw runtime_error("unregistered element with id = " + to_string(id));
        }

    private:
        static
        pqxx::result getElems(std::string const& tableName, Transaction& txn) {
            return txn.exec(
                (
                    "SELECT * FROM %s;"_fmt % tableName
                ).str()
            );
        }

        static
        void insertIntoTable(std::string const& tableName, Transaction& txn) {
            for (auto& [name, _] : registry()) {              
                txn.exec_params(
                    (
                        "INSERT INTO %s (name) VALUES ($1);"_fmt % tableName
                    ).str(),
                    name
                );
            }
        }

        static
        void elemsInit(std::string const& tableName, Transaction& txn) {
            for (auto const& row : getElems(tableName, txn)) {              
                init(
                    get(row, "name"),
                    Elem{row}
                );
            }
        }

    private:
        static Registry registry_;
    };

   

    namespace Roles
    {
        struct Table {
            Id id = 0;
            std::string name{};

        public:
            Table(pqxx::result::reference const& ref)
                : id(get<Id>(ref, "id"))
                , name(get(ref, "name"))
            {}
        };
        
        using Role = EnumFromTable<Table>;
    
        extern Role admin;
        extern Role teacher;
        extern Role student;
        extern Role none;    
    }

    template <>
    EnumFromTable<Roles::Table>::Registry EnumFromTable<Roles::Table>::registry_{};
    
    using Roles::Role;

    #define ROLE_REGISTRATION(name) Roles::Role Roles::name(#name);

    ROLE_REGISTRATION(admin);
    ROLE_REGISTRATION(teacher);
    ROLE_REGISTRATION(student);
    ROLE_REGISTRATION(none);

    namespace QuestionTypes
    {
        struct Table {
            Id id = 0;
            std::string name{};

        public:
            Table(pqxx::result::reference const& ref)
                : id(get<Id>(ref, "id"))
                , name(get(ref, "name"))
            {}
        };
        
        using QuestionType = EnumFromTable<Table>;
    
        extern QuestionType multipleChoice; 
    }

    template <>
    EnumFromTable<QuestionTypes::Table>::Registry EnumFromTable<QuestionTypes::Table>::registry_{};
    
    using QuestionTypes::QuestionType;

    QuestionType QuestionTypes::multipleChoice("multipleChoice");
    

    class Parameters {
        std::map<std::string, std::string> params_{};
        std::string resource_{};

    public:
        using Names = std::vector<std::string>;

    public:
        explicit
        Parameters(std::string const& resource)
            : resource_(resource)
        {}

        explicit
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

        template <typename T>
        T get(std::string const& name) const;
    };

    template <>
    int Parameters::get<int>(std::string const& name) const {
        return stoi(get(name));
    }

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
            Role::initialize("roles", txn);
            QuestionType::initialize("questions_types", txn);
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
        using PNames = Parameters::Names;
        using Resource = std::string;

        using ResId = std::size_t;
        using Method = http::verb;
        using PKey = std::pair<ResId, Method>;

        struct Data {
            Handler handler;
        };
    
        struct ForRegex {
            ResId id = 0;
            std::regex pattern{};
            PNames pNames{};
        };
    
    private:
        std::map<Resource, ResId> resources_{};
        std::map<Resource, ForRegex> regexResources_{};

        mutable ResId currentId = 0;

        std::map<PKey, Data> data{};

    public:
        class HandlerSetter {
        public:
            using MethodHandler = std::pair<Method, Handler>;
        
        private:
            std::vector<MethodHandler> mh{};

        public:
            HandlerSetter(std::initializer_list<MethodHandler> initList)
                : mh(initList.begin(), initList.end())
            {}

            void forResource(Resource const& resourcePath, HandlerManager& manager) const {
                checkPath(resourcePath);

                auto res = getResource(resourcePath);
                auto pNames = getParamsNames(resourcePath);

                for (auto& [method, handler] : mh) {
                    if (pNames.size()) {
                        manager.setHandler(res, pNames, method, handler);
                    } else {
                        manager.setHandler(res, method, handler);
                    }
                }
            }
        
        private:
            void checkPath(std::string const& path) const {
                regex pattern(R"(^(/[\w-]+(/\{\w+\})?)+/?$)");

                if (not regex_match(path, pattern)) {
                    throw invalid_argument("неверный формат пути до ресурса");
                }
            }

            Resource getResource(std::string const& path) const {
                regex placeholder(R"(/\{\w+\})");
                return regex_replace(path, placeholder, "/(\\d+)");
            }

            PNames getParamsNames(std::string const& path) const {
                PNames pNames{};

                regex pattern(R"(\{(\w+)\})");
                smatch match;
                auto it = path.cbegin();

                while (regex_search(it, path.cend(), match, pattern)) {
                    if (match.size() > 1) {                        
                        pNames.emplace_back(match[1].str());
                    }
                    
                    it = match.suffix().first;
                }

                return pNames;
            }
        };

    private:
        ResId getResourceid(Resource const& resource, Parameters& params) const {
            try {
                return resources_.at(resource);
            } catch (out_of_range) {}

            for (auto const& [_, fr] : regexResources_) {            
                if (smatch match; regex_match(resource, match, fr.pattern)) {
                    params = Parameters(fr.pNames, match);
                    return fr.id;
                }
            }

            throw NotFound(resource);
        }

        Data const& getData(PKey pKey, Resource const& resource) const {
            try {
                return data.at(pKey);
            } catch (out_of_range) {
                throw MethodNotAllowed(pKey.second, resource);
            }
        }

        ResId currentResId() const noexcept {
            return data.size() + 1;
        }

    public:
        void setHandler(std::string const& resource, Method method, Handler handler) {
            auto& id = resources_[resource];
            
            if (id == 0) {
                id = currentResId();
            }

            data[{id, method}] = {
                move(handler)
            };
        }

        void setHandler(std::string const& resource, PNames const& pNames, Method method, Handler handler) {
            auto& forRegex = regexResources_[resource];
            
            if (forRegex.id == 0) {
                forRegex = {
                    currentResId(),
                    regex(resource),
                    pNames
                };
            }

            data[{forRegex.id, method}] = {
                move(handler)
            };
        }
    
        std::string handle(Request const& request) const {
            auto method = request.method();
            auto resource = url(request.target()).path();

            Parameters params(resource);

            try {
                auto id = getResourceid(resource, params);
                auto& [handler] = getData({id, method}, resource);
                
                Transaction txn(Logic::get().connection());
                auto res = handler(params, request, txn);
                txn.commit();
                return res;

            } catch(HttpException const& e) {
                throw e;
            } catch (exception const& e) {
                cerr << e.what() << endl;
        cout << typeid(e).name() << endl;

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
            try {
                return queries_.at(name);
            } catch (out_of_range) {
                others_.push_back(other);
                return others_.back();
            }
        }

        bool empty() const noexcept {
            return queries_.empty();
        }
    };

    #define DEF_HANDLER(handlerName)\
    string handlerName(Parameters const& params, Request const& request, Transaction& txn)

    pqxx::result::reference getRow(pqxx::result const& res) {
        if (res.size() != 1) {
            throw std::runtime_error(
                ("ожидалась 1 строка, а не %d"_fmt % res.size()).str()
            );
        }

        return res.front();
    }


    template <typename T>
    nlohmann::json toJsonList(pqxx::result const& result) {
        nlohmann::json j{};

        for (auto const& row : result) {
            j.push_back(T(row).toJson());
        }

        return j;
    }


    class Execution {
        using SqlErrCode = std::string;
        using Thrower = std::function<void()>;
        using Trigger = std::function<bool()>;
        
        using TriggerThrower = std::pair<Trigger, Thrower>;
        using TriggerThrowers = std::vector<TriggerThrower>;

        Transaction& transaction_;
        std::string query_{};

        std::map<SqlErrCode, Thrower> throwers_{};
        std::map<SqlErrCode, TriggerThrowers> triggerThrowers_{};

    private:
        std::string strCode(int code_) const {
            if (auto code = to_string(code_); code.size() == 5) {
                return code;                
            }

            throw runtime_error("код ошибки должен быть пятизначным");
        }
    
    public:
        explicit
        Execution(Transaction& txn, std::string query)
            : transaction_(txn)
            , query_(move(query))
        {}

        template <typename Exception>
        Execution& addException(int sqlErrCode, Exception e) {
            throwers_.try_emplace(
                strCode(sqlErrCode),
                [e_ = move(e)] { throw e_; }
            );

            return *this;
        }

        template <typename Exception>
        Execution& addTrigger(int sqlErrCode, Trigger t,  Exception e) {
            auto& tts = triggerThrowers_[strCode(sqlErrCode)];

            tts.emplace_back(
                move(t),
                [e_ = move(e)] { throw e_; }
            );
    
            return *this;
        }

        template <typename... Ts>
        decltype(auto) operator()(Ts&&... ts) {
            try {
                return transaction_.exec_params(
                    query_,
                    std::forward<Ts>(ts)...
                );
            } catch(pqxx::sql_error const& e) {
                auto code = e.sqlstate();

                if (auto it = triggerThrowers_.find(code); it != triggerThrowers_.end()) {
                    for (auto& [trigger, thrower] : it->second) {
                        if (trigger()) {
                            thrower();
                        }
                    }
                }

                if (auto it = throwers_.find(code); it != throwers_.end()) {
                    it->second();
                }

                throw;
            }
        }
    };

    template <typename Object>
    Object getById(Id id, Transaction& txn, std::string const& space, std::string const& resource_ = "") {
        auto res = txn.exec_params(
            (
                "SELECT * FROM %s.get_by_id($1);"_fmt % space
            ).str(),
            id
        );

        auto& resource = (resource_ != "") ? resource_ : space;

        if (res.empty()) {
            throw NotFound("%s with id = %d"_fmt % resource % id);
        }

        return Object(res);
    }


    

    class User {
    public:
        Id id = 0;
        Id role_id = 0;

        std::string surname{};
        std::string name{};
        std::string middle_name{};

        std::string login{};
        std::string password_hash{};
        std::string salt{};

        bool changed_password =false;

    public:
        explicit User(pqxx::result::reference const&);
        explicit User(pqxx::result const&);
        explicit User(nlohmann::json const&);

        Role role() const;
        nlohmann::json toJson() const;

    public:
        struct IMyself {
            Id id = 0;
            Role role = Roles::none;
        };

        using SubjectWithRights = std::variant<Role, IMyself>;

        void authorize(SubjectWithRights) const;
        void authorize(std::initializer_list<SubjectWithRights>) const;

        static User authentication(Request const&, Transaction&);
    
    public:
        static
        User getById(Id id_, Transaction& txn) {
            return AppLogic::getById<User>(id_, txn, "user_", "user");
        }
    
    private:
        void checkPassword(std::string const&) const;
        void resetPassword(std::string const&);
        bool checkSubject(SubjectWithRights) const;

        void deleteDependencies(Transaction&);

    public:
        static std::string auth(Parameters const&, Request const&, Transaction&);
        
        static std::string post(Parameters const&, Request const&, Transaction&);
        static std::string getByIdR(Parameters const&, Request const&, Transaction&);
        static std::string getAll(Parameters const&, Request const&, Transaction&);
        static std::string delete_(Parameters const&, Request const&, Transaction&);

        static std::string changeRole(Parameters const&, Request const&, Transaction&);
        static std::string changePassword(Parameters const&, Request const&, Transaction&);
        static std::string changeFullname(Parameters const&, Request const&, Transaction&);
    
    public:
        class Teacher; friend Teacher;
        class Student; friend Student;
    };


    class User::Teacher {
    public:
        static std::string getSubjects(Parameters const&, Request const&, Transaction&);
        static std::string addSubject(Parameters const&, Request const&, Transaction&);
        static std::string deleteSubject(Parameters const&, Request const&, Transaction&);
    };


    class User::Student {
    public:
        static std::string getTestsResults(Parameters const&, Request const&, Transaction&);
    };


    class Faculty {
        Id id = 0;
        std::string name{};

    public:
        explicit Faculty(pqxx::result::reference const&);
        explicit Faculty(pqxx::result const&);

        json toJson() const;

    public:
        static
        Faculty getById(Id id_, Transaction& txn) {
            return AppLogic::getById<Faculty>(id_, txn, "faculty");
        }

    public:
        static std::string getAll(Parameters const&, Request const&, Transaction&);
        static std::string post(Parameters const&, Request const&, Transaction&);
        static std::string patchName(Parameters const&, Request const&, Transaction&);
        static std::string delete_(Parameters const&, Request const&, Transaction&);

        static std::string getGroups(Parameters const&, Request const&, Transaction&);
    };


    class Group {
        Id id = 0;
        Id faculty_id = 0;
        std::string name{};

    public:
        explicit Group(pqxx::result::reference const&);
        explicit Group(pqxx::result const&);

        nlohmann::json toJson() const;

    public:
        static
        Group getById(Id id_, Transaction& txn) {
            return AppLogic::getById<Group>(id_, txn, "group_", "group");
        }

    public:
        static std::string getAll(Parameters const&, Request const&, Transaction&);
        static std::string getOne(Parameters const&, Request const&, Transaction&);
        static std::string post(Parameters const&, Request const&, Transaction&);
        static std::string patchName(Parameters const&, Request const&, Transaction&);
        static std::string delete_(Parameters const&, Request const&, Transaction&);

        static std::string getStudents(Parameters const&, Request const&, Transaction&);
        static std::string addStudent(Parameters const&, Request const&, Transaction&);
        static std::string deleteStudent(Parameters const&, Request const&, Transaction&);
        static std::string newGroupForStudent(Parameters const&, Request const&, Transaction&);

        static std::string getSubjects(Parameters const&, Request const&, Transaction&);
        static std::string addSubject(Parameters const&, Request const&, Transaction&);
        static std::string deleteSubject(Parameters const&, Request const&, Transaction&);
    };


    class Subject {
        Id id = 0;
        std::string name{};
        std::string description{};

    public:
        explicit Subject(pqxx::result::reference const&);
        explicit Subject(pqxx::result const&);

        nlohmann::json toJson() const;

    public:
        static
        Subject getById(Id id_, Transaction& txn) {
            return AppLogic::getById<Subject>(id_, txn, "subject");
        }
    
    public:
        static std::string getAll(Parameters const&, Request const&, Transaction&);
        static std::string getOne(Parameters const&, Request const&, Transaction&);
        static std::string post(Parameters const&, Request const&, Transaction&);
        static std::string patchName(Parameters const&, Request const&, Transaction&);
        static std::string patchDescription(Parameters const&, Request const&, Transaction&);
        static std::string delete_(Parameters const&, Request const&, Transaction&);
        
        static std::string getGroups(Parameters const&, Request const&, Transaction&);
        static std::string getTeachers(Parameters const&, Request const&, Transaction&);
    };


    class GTS {
        Id id = 0;
        Id group_id = 0;
        Id teacher_id = 0;
        Id subject_id = 0;

    private:
        using Self = GTS;
    
    public:
        explicit GTS(pqxx::result::reference const&);
        explicit GTS(pqxx::result const&);
        explicit GTS(nlohmann::json const&);

        nlohmann::json toJson() const;
    
    public:
        static
        Self getById(Id id_, Transaction& txn) {
            return AppLogic::getById<Self>(
                id_,
                txn,
                "gts",
                "connection between teacher, group and subject"
            );
        }

    public:
        static std::string getSome(Parameters const&, Request const&, Transaction&);
        static std::string post(Parameters const&, Request const&, Transaction&);
        static std::string delete_(Parameters const&, Request const&, Transaction&);
    };


    class Attempt;
    class Answer;

    struct Test {
        Id id = 0;
        Id teacher_subject_id = 0;

        std::string name{};
        std::string description{};

        int questions_count = 0;
        double max_points = 0;
        
        int attempts_limit = 0;
        std::string final_attempt_is{};

        bool show_previous_answers = false;
        bool show_results_details = false;
        bool only_for_my_groups = false;

        int time_limit = 0;

        std::string available_from{};
        std::string available_until{};
    
    public:
        explicit Test(pqxx::result::reference const&);
        explicit Test(pqxx::result const&);
        explicit Test(nlohmann::json const&);

        nlohmann::json toJson() const;
        
        void checkTimePeriod() const;
        void checkDuration(Attempt const& attempt, Timestamp const&) const;
        void chechAnswersCnt(int) const;
        void attemptFinish(Id, Timestamp const&, Transaction&) const;
    
    public:
        static
        void toAnswer(Answer, Id, Transaction&);

        static
        nlohmann::json filterResults(Id, Id, User const&, Request const&, Transaction&);

        static
        Test getById(Id id_, Transaction& txn) {
            return AppLogic::getById<Test>(
                id_,
                txn,
                "test"
            );
        }
    
        static
        nlohmann::json getFull_(Id testId, Role, Transaction&);

    public:
        static std::string getSome(Parameters const&, Request const&, Transaction&);
        static std::string getOne(Parameters const&, Request const&, Transaction&);
        static std::string getFull(Parameters const&, Request const&, Transaction&);
        static std::string getQuestions(Parameters const&, Request const&, Transaction&);
        static std::string getGroups(Parameters const&, Request const&, Transaction&);
        static std::string getStudents(Parameters const&, Request const&, Transaction&);
        static std::string getResults(Parameters const&, Request const&, Transaction&);
        static std::string getStudentResult(Parameters const&, Request const&, Transaction&);
        static std::string getStudentAttempts(Parameters const&, Request const&, Transaction&);
        static std::string getStudentOneAttempt(Parameters const&, Request const&, Transaction&);
        static std::string getStudentOneAnswers(Parameters const&, Request const&, Transaction&);
        static std::string getStudentOneResults(Parameters const&, Request const&, Transaction&);

        static std::string post(Parameters const&, Request const&, Transaction&);
        static std::string addQuestion(Parameters const&, Request const&, Transaction&);
        static std::string addIgnoredStudent(Parameters const&, Request const&, Transaction&);
        static std::string addIgnoredGroup(Parameters const&, Request const&, Transaction&);
        static std::string addAttempt(Parameters const&, Request const&, Transaction&);
        static std::string addAnswers(Parameters const&, Request const&, Transaction&);

        static std::string delete_(Parameters const&, Request const&, Transaction&);
        static std::string deleteQuestion(Parameters const&, Request const&, Transaction&);
        static std::string deleteIgnoredStudent(Parameters const&, Request const&, Transaction&);
        static std::string deleteIgnoredGroup(Parameters const&, Request const&, Transaction&);

        static std::string putTest(Parameters const&, Request const&, Transaction&);
        static std::string putQuestion(Parameters const&, Request const&, Transaction&);
        
        static std::string changeTestForMyGroup(Parameters const&, Request const&, Transaction&);
        static std::string changeQuestionPoints(Parameters const&, Request const&, Transaction&);
    };

    struct TestResult {
        Id test_id = 0;
        Id student_id = 0;
        Id attempt_id = 0;

        double percentage = 0;
        double points = 0;

    public:
        TestResult() = default;
        explicit TestResult(pqxx::result::reference const&);
        explicit TestResult(pqxx::result const&);
        explicit TestResult(nlohmann::json const&);

        nlohmann::json toJson() const;
    };


    struct AnswerResult {
        Id id = 0;
        Id answer_id = 0;

        double percentage = 0;
        double points = 0;

        nlohmann::json details{};
    
    public:
        AnswerResult() = default;
        explicit AnswerResult(pqxx::result::reference const&);
        explicit AnswerResult(pqxx::result const&);
        explicit AnswerResult(nlohmann::json const&);

        nlohmann::json toJson() const;
    };


    struct QuestionTable {
        Id id = 0;
        Id type_id = 0;
        Id test_id = 0;

        int number = 0;
        double max_points = 0;

        std::string question_text{};

        nlohmann::json specification{};
        nlohmann::json right_answer{};

    public:
        explicit QuestionTable(pqxx::result::reference const&);
        explicit QuestionTable(pqxx::result const&);
        explicit QuestionTable(nlohmann::json const&);

        nlohmann::json toJson() const;

        Id post(Id testId, Transaction& txn) const;
    
    public:
        static
        QuestionTable getById(Id id_, Transaction& txn) {
            return AppLogic::getById<QuestionTable>(
                id_,
                txn,
                "question"
            );
        
        }

        static
        nlohmann::json getByTestId(Id, Role, Transaction&);
    };


    struct QuestionBase
        : public QuestionTable 
    {
        QuestionBase(QuestionType type, QuestionTable&& impl)
            : QuestionTable(std::move(impl))
        {
            if (type_id != type.id()) {
                throw std::runtime_error(
                    (
                        "ожидался тип вопроса %s (id=%d), получен %s (id=%d)"_fmt
                        % type.name()
                        % type.id()
                        % QuestionType::fromId(type_id).name()
                        % type_id
                    ).str()
                );
            }
        }

    public:
        virtual AnswerResult checkAnswer(Answer const&) const = 0;
    };


    class MultipleChoice
        : public QuestionBase
    {
    public:
        MultipleChoice(QuestionTable&& impl)
            : QuestionBase(
                QuestionTypes::multipleChoice,
                std::move(impl)
            )
        {}

        AnswerResult checkAnswer(Answer const&) const override;
    };


    class Question {
        std::unique_ptr<QuestionBase> ptr_{nullptr};

    private:
        static
        QuestionBase* create(QuestionTable impl);

    public:
        template <typename... Ts>
        explicit
        Question(Ts&&... ts)
            : ptr_(create(std::forward<Ts>(ts)...))
        {}

        nlohmann::json toJson() const {
            return ptr_->toJson();
        }

        decltype(auto) getImpl() const noexcept {
            return static_cast<QuestionTable const&> (*ptr_);
        }

        AnswerResult checkAnswer(Answer const& answer) const {
            return ptr_->checkAnswer(answer);
        }

    public:
        static
        Question getById(Id id, Transaction& txn) {
            return Question(
                QuestionTable::getById(id, txn)
            );
        }
    };


    QuestionBase* Question::create(QuestionTable impl) {
        using namespace QuestionTypes;

        auto type = QuestionType::fromId(impl.type_id);

        return static_cast<QuestionBase*>(
            type == multipleChoice ? new MultipleChoice(move(impl))
          : nullptr
        );
    }
        

    struct Answer {
        Id id = 0;
        Id question_id = 0;
        Id attempt_id = 0;

        nlohmann::json answer{};
    
    public:
        explicit Answer(pqxx::result::reference const&);
        explicit Answer(pqxx::result const&);
        explicit Answer(nlohmann::json const&);

        nlohmann::json toJson() const;
    
    public:
        static
        Answer getById(Id id_, Transaction& txn) {
            return AppLogic::getById<Answer>(id_, txn, "answer");
        }
    };


    struct Attempt {
        Id id = 0;
        Id student_id = 0;
        Id test_id = 0;

        int number = 0;
        double points = 0;

        std::string start{};
        std::string finish{};
    
    public:
        explicit Attempt(pqxx::result::reference const&);
        explicit Attempt(pqxx::result const&);

        void loadAnswersResults(pqxx::result::reference const&);

        nlohmann::json toJson() const;
        void checkOwner(User const&) const;

        Timestamp startTime() const;
        Timestamp finishTime() const;

        void setStartTime(Timestamp const&);
        void setFinishTime(Timestamp const&);

    public:
        static
        Attempt getById(Id id_, Transaction& txn) {
            return AppLogic::getById<Attempt>(id_, txn, "attempt");
        }

    public:
        static std::string getOne(Parameters const&, Request const&, Transaction&);
        static std::string getAnswers(Parameters const&, Request const&, Transaction&);
        static std::string getResults(Parameters const&, Request const&, Transaction&);
    };

// -----------------------------------------------------------------------------


    #define GET(field) field(get<decltype(field)>(ref, #field))

    User::User(pqxx::result::reference const& ref)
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


    User::User(pqxx::result const& res)
        : User(getRow(res))
    {}


    #define GET(field) field(get<decltype(field)>(j, #field))
    #define GET_OR(field, other) field(getOr<decltype(field)>(j, #field, other))
    
    User::User(nlohmann::json const& j)
        : GET_OR(id, -1)
        , GET(role_id)
        , GET(surname)
        , GET(name)
        , GET(middle_name)
        , GET(login)
        , GET_OR(password_hash, "")
        , GET_OR(salt, "")
        , GET_OR(changed_password, true)
    {}

    #undef GET_OR
    #undef GET


    #define SET(field) {#field, field}

    json User::toJson() const {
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


    Role User::role() const {
        return Role::fromId(role_id);
    }


    string passwordHash(string const& password, string const& salt) {
        return (
            "%x"_fmt % std::hash<string>{}(salt + password)
        ).str(); 
    }


    string genSalt() {
        return "1234567";
    }
    

    void User::checkPassword(string const& password) const {
        if (passwordHash(password, salt) != password_hash) {
            throw Unauthorized("неверный пароль пользователя");
        }
    }


    void User::resetPassword(string const& newPassword) {
        salt = genSalt();
        password_hash = passwordHash(newPassword, salt);
    }


    bool User::checkSubject(SubjectWithRights subject) const {
        auto index = subject.index();

        if (index == 0) return get<Role>(subject) == role();
        if (index == 1) {
            auto i = get<IMyself>(subject);
            return i.id == id and (i.role != Roles::none or i.role == role());
        }
    }
    

    void User::authorize(SubjectWithRights subject) const {
        if (not checkSubject(subject)) {
            throw NotEnoughRights("for role '%s'"_fmt % role().name());
        }
    }


    void User::authorize(initializer_list<SubjectWithRights> subjects) const {
        for (auto& subject : subjects) {
            if (checkSubject(subject)) {
                return;
            }
        }

        throw NotEnoughRights("for role '%s'"_fmt % role().name());
    }


    User User::authentication(Request const& request, Transaction& txn) {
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


    DEF_HANDLER(User::auth) {
        return authentication(request, txn).toJson().dump();
    }


    DEF_HANDLER(User::getByIdR) {
        auto userId = stoi(params.get("user_id"));
        auto requester = authentication(request, txn);

        requester.authorize({
            Roles::admin, IMyself{userId}
        });

        if (requester.id == userId) {
            return requester.toJson().dump();
        }

        return getById(userId, txn).toJson().dump();
    }


    DEF_HANDLER(User::changePassword) {
        auto userId = stoi(params.get("user_id"));
        auto requester = authentication(request, txn);

        requester.authorize({
            Roles::admin, IMyself{userId}
        });

        auto isAdmin = requester.role() == Roles::admin;
        auto user = getById(userId, txn);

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

    
    DEF_HANDLER(User::getAll) {
        authentication(request, txn).authorize(
            Roles::admin
        );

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

        return toJsonList<User>(res).dump();
    }


    DEF_HANDLER(User::post) {
        authentication(request, txn).authorize(
            Roles::admin
        );
            
        auto j = json::parse(request.body());
        User user(j);
        user.resetPassword(get(j, "password"));

        auto postUser = Execution(
            txn,
            "SELECT * FROM user_.post($1, $2, $3, $4, $5, $6, $7, $8);"
        ).addException(
            23505,
            Conflict("пользователь с login = '%s' уже существует"_fmt % user.login)
        ).addException(
            23503,
            NotFound("role with id = %d"_fmt % user.role_id)
        );

        auto id = get<Id>(
            postUser(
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
    }
      
    
    DEF_HANDLER(User::changeFullname) {
        authentication(request, txn).authorize(
            Roles::admin
        );
            
        auto userId = params.get<Id>("user_id");
        auto j = json::parse(request.body());

        auto patchFullname = Execution(
            txn,
            "CALL user_.patch_fullname($1, $2, $3, $4);"
        ).addException(
            23503,
            NotFound("user with id = %d"_fmt % userId)
        );

        patchFullname(
            userId,
            get(j, "surname"),
            get(j, "name"),
            get(j, "middle_name")
        );

        return "";
    }


    void User::deleteDependencies(Transaction& txn) {
        if (role() == Roles::admin) {
            return;
        }

        if (role() == Roles::student) {
            txn.exec_params("CALL user_.delete_student_dependencies($1);", id);
        } else {
            txn.exec_params("CALL user_.delete_teacher_dependencies($1);", id);
        }
    }
       
    
    DEF_HANDLER(User::changeRole) {
        authentication(request, txn).authorize(
            Roles::admin
        );

        auto userId = params.get<Id>("user_id");
        auto user = getById(userId, txn);

        auto newRoleId = Role::fromId(
            get<Id>(
                json::parse(request.body()),
                "new_role_id"
            )
        ).id();

        if (newRoleId != user.role_id) {
            user.deleteDependencies(txn);
            txn.exec_params("CALL user_.patch_role($1, $2);", user.id, newRoleId);
        }

        return "";
    }
    

    DEF_HANDLER(User::delete_) {
        authentication(request, txn).authorize(
            Roles::admin
        );

        Queries queries(request);
        auto userId = params.get<Id>("user_id");
        auto user = getById(userId, txn);

        if (queries.getOr("cascade", "n") == "y") {
            user.deleteDependencies(txn);
        }

        auto deleteUser = Execution(
            txn,
            "CALL user_.delete($1);"
        ).addTrigger(
            23503,
            [&] { return user.role() == Roles::teacher; },
            BadRequest(
                "невозможно удалить преподавателя, т.к. существуют связанные с ним групы и предметы"
            )
        ).addTrigger(
            23503,
            [&] { return user.role() == Roles::student; },
            BadRequest(
                "невозможно удалить студента, т.к. существуют связанные с ним тесты"
            )
        );

        deleteUser(userId);
        return "";
    }

//----------------------------------------------------------------------------------

    #define GET(field) field(get<decltype(field)>(ref, #field))
  
    Faculty::Faculty(pqxx::result::reference const& ref)
        : GET(id)
        , GET(name)
    {}

    #undef GET


    Faculty::Faculty(pqxx::result const& res)
        : Faculty(getRow(res))
    {}
    

    json Faculty::toJson() const {
        return {
            {"id", id},
            {"name", name}
        };
    }


    DEF_HANDLER(Faculty::getAll) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        return toJsonList<Faculty>(
            txn.exec("SELECT * FROM faculty.get();")
        )
        .dump();
    }


    DEF_HANDLER(Faculty::post) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto name = get(
            json::parse(request.body()),
            "faculty_name"
        );

        auto postFaculty = Execution(
            txn,
            "SELECT * FROM faculty.post($1)"
        ).addException(
            23505,
            Conflict("факультет с name = '%s' уже существует"_fmt % name)
        );

        auto id = get<Id>(postFaculty(name), "id");
        return json{{"id", id}}.dump();
    }


    DEF_HANDLER(Faculty::patchName) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto facultyId = params.get<Id>("faculty_id");
        auto name = get(
            json::parse(request.body()),
            "new_faculty_name"
        );

        auto patchName = Execution(
            txn,
            "CALL faculty.patch_name($1, $2);"
        ).addException(
            20503,
            NotFound("faculty with id = %d"_fmt % facultyId)
        );
        
        patchName(facultyId, name);
        return "";
    }


    DEF_HANDLER(Faculty::delete_) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto facultyId = params.get<Id>("faculty_id");
        getById(facultyId, txn);
        
        Queries queries(request);

        if (queries.getOr("cascade", "n") == "y") {
            txn.exec_params("CALL faculty.delete_dependencies($1)", facultyId);
        }

        auto deleteFaculty = Execution(
            txn,
            "CALL faculty.delete($1)"
        ).addException(
            23503,
            BadRequest("невозможно удалить факультет, т.к. существуют связанные с ним группы")
        );

        deleteFaculty(facultyId);
        return "";
    }
    

    DEF_HANDLER(Faculty::getGroups) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto facultyId = params.get("faculty_id");
        
        auto getGroups_ = Execution(
            txn,
            "SELECT * FROM faculty.get_groups($1)"
        ).addException(
            20503,
            NotFound("faculty with id = %d"_fmt % facultyId)
        );

        return toJsonList<Group>(
            getGroups_(facultyId)
        )
        .dump();
    }


//---------------------------------------------------------
    
    #define GET(field) field(get<decltype(field)>(ref, #field))
    
    Group::Group(pqxx::result::reference const& ref)
        : GET(id)
        , GET(name)
        , GET(faculty_id)
    {}
    
    #undef GET
    

    Group::Group(pqxx::result const& res)
        : Group(getRow(res))
    {}
        

    json Group::toJson() const {
        return {
            {"id", id},
            {"faculty_id", faculty_id},
            {"name", name}
        };
    }
    

    DEF_HANDLER(Group::getAll) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        return toJsonList<Group>(
            txn.exec("SELECT * FROM group_.get();")
        )
        .dump();
    }


    DEF_HANDLER(Group::getOne) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        return getById(
            params.get<Id>("group_id"),
            txn
        )
        .toJson().dump();
    }

    
    DEF_HANDLER(Group::post) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );
    
        auto j = json::parse(request.body());
        auto name = get(j, "group_name");
        auto facultyId = get<Id>(j, "faculty_id");

        auto postGroup = Execution(
            txn,
            "SELECT * FROM group_.post($1, $2)"
        ).addException(
            23505,
            Conflict("группа с name = '%s' уже существует"_fmt % name)
        ).addException(
            23503,
            NotFound("faculty with id = %d"_fmt % facultyId)
        );

        auto id = get<Id>(
            postGroup(facultyId, name),
            "id"
        );

        return json{{"id", id}}.dump();
    }
    

    DEF_HANDLER(Group::patchName) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );
    
        auto groupId = params.get("group_id");
        auto newName = get(
            json::parse(request.body()),
            "new_group_name"
        );

        auto patchName_ = Execution(
            txn,
            "CALL group_.patch_name($1, $2)"
        ).addException(
            23503,
            NotFound("group with id = %d"_fmt % groupId)
        );
    
        patchName_(groupId, newName);
        return "";
    }
    
    
    DEF_HANDLER(Group::delete_) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto groupId = params.get<Id>("group_id");
        getById(groupId, txn);

        Queries queries(request);
        
        if (queries.getOr("cascade", "n") == "y") {
            txn.exec_params("CALL group_.delete_dependencies($1)", groupId);
        }

        auto deleteGroup = Execution(
            txn,
            "CALL group_.delete($1)"
        ).addException(
            23503,
            BadRequest("невозможно удалить группу, в которой есть студенты")
        );

        deleteGroup(groupId);
        return "";
    }


    DEF_HANDLER(Group::getStudents) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto groupId = params.get<Id>("group_id");
        getById(groupId, txn);

        return toJsonList<User>(
            txn.exec_params(
                "SELECT * FROM group_.get_students($1)",
                groupId
            )
        )
        .dump();
    }
    
    
    DEF_HANDLER(Group::addStudent) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto groupId = params.get<Id>("group_id");
        auto studentId = params.get<Id>("student_id");
        auto user = User::getById(studentId, txn);

        if (user.role() != Roles::student) {
            throw BadRequest("пользователь с id = %d не является студентом"_fmt % studentId);
        }

        auto addStudent_ = Execution(
            txn,
            "CALL group_.add_student($1, $2)"
        ).addException(
            23503,
            NotFound("group with id = %d"_fmt % groupId)
        ).addException(
            23505,
            Conflict("student with id = %d has already been added"_fmt % studentId)
        );

        addStudent_(groupId, studentId);
        return "";
    }


    DEF_HANDLER(Group::deleteStudent) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto groupId = params.get<Id>("group_id");
        auto studentId = params.get<Id>("student_id");
        
        User::getById(studentId, txn);
        Group::getById(groupId, txn);

        txn.exec_params(
            "CALL group_.delete_student($1, $2);",
            groupId,
            studentId
        );

        return "";
    }


    DEF_HANDLER(Group::newGroupForStudent) {
        Group::deleteStudent(params, request, txn);

        auto newGroupId = get<Id>(
            json::parse(request.body()),
            "new_group_id"
        );
        auto studentId = params.get<Id>("student_id");

        auto changeGroup = Execution(
            txn,
            "group_.add_student($1, $2);"
        ).addException(
            23503,
            NotFound("group with id = %d"_fmt % newGroupId)
        );
        
        changeGroup(newGroupId, studentId);
        return "";
    }


    DEF_HANDLER(Group::getSubjects) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto groupId = params.get<Id>("group_id");
        getById(groupId, txn);

        return toJsonList<Subject>(
            txn.exec_params(
                "SELECT * FROM group_.get_subjects($1)",
                groupId
            )
        )
        .dump();
    }
    
    
    DEF_HANDLER(Group::addSubject) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto groupId = params.get<Id>("group_id");
        auto subjectId = params.get<Id>("subject_id");
        getById(groupId, txn);

        auto addSubject = Execution(
            txn,
            "CALL group_.add_subject($1, $2)"
        ).addException(
            23503,
            NotFound("subject with id = %d"_fmt % subjectId)
        ).addException(
            23505,
            Conflict("subject with id = %d has already been added"_fmt % subjectId)
        );

        addSubject(groupId, subjectId);
        return "";
    }


    DEF_HANDLER(Group::deleteSubject) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto groupId = params.get<Id>("group_id");
        auto subjectId = params.get<Id>("subject_id");
        
        Group::getById(groupId, txn);
        Subject::getById(subjectId, txn);

        txn.exec_params(
            "CALL group_.delete_subject($1, $2);",
            groupId,
            subjectId
        );

        return "";
    }


    #define GET(field) field(get<decltype(field)>(ref, #field))
    
    Subject::Subject(pqxx::result::reference const& ref)
        : GET(id)
        , GET(name)
        , GET(description)
    {}
    
    #undef GET


    Subject::Subject(pqxx::result const& res)
        : Subject(getRow(res))
    {}
        

    json Subject::toJson() const {
        return {
            {"id", id},
            {"name", name},
            {"description", description}
        };
    }
    

    DEF_HANDLER(Subject::getAll) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );
    
        return toJsonList<Subject>(
            txn.exec(
                "SELECT * FROM subject.get();"
            )
        )
        .dump();
    }
            

    DEF_HANDLER(Subject::getOne) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        return getById(
            params.get<Id>("subject_id"),
            txn
        )
        .toJson().dump();
    }


    DEF_HANDLER(Subject::post) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );
    
        auto j = json::parse(request.body());
        auto name = get(j, "subject_name");
        auto description = get(j, "description");
    
        auto postSubject= Execution(
            txn,
            "SELECT * FROM subject.post($1, $2)"
        ).addException(
            23505,
            Conflict("subject with name = '%s' уже существует"_fmt % name)
        );

        auto id = get<Id>(
            postSubject(name, description),
            "id"
        );
        return json{{"id", id}}.dump();
    }
    

    DEF_HANDLER(Subject::patchName) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );
    
        auto newName = get(
            json::parse(request.body()),
            "new_subject_name"
        );
        auto subjectId = params.get<Id>("subject_id");

        auto patchName_ = Execution(
            txn,
            "CALL subject.patch_name($1, $2);"
        ).addException(
            23503,
            NotFound("subject with id = %d"_fmt % subjectId)
        );
    
        patchName_(subjectId, newName);
        return "";
    }
            
        
    DEF_HANDLER(Subject::patchDescription) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );
    
        auto newDescription = get(
            json::parse(request.body()),
            "new_subject_description"
        );
        auto subjectId = params.get<Id>("subject_id");

        auto patchDesc = Execution(
            txn,
            "CALL subject.patch_description($1, $2);"
        ).addException(
            23503,
            NotFound("subject with id = %d"_fmt % subjectId)
        );
    
        patchDesc(subjectId, newDescription);       
        return "";
    }


    DEF_HANDLER(Subject::delete_) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto subjectid = params.get<Id>("subject_id");
        getById(subjectid, txn);

        Queries queries(request);
        
        if (queries.getOr("cascade", "n") == "y") {
            txn.exec_params("CALL subject.delete_dependencies($1);", subjectid);
        }

        auto deleteSubject = Execution(
            txn,
            "CALL subject.delete($1);"
        ).addException(
            23503,
            BadRequest("невозможно удалить предмет, с которым связанны преподаватели или группы")
        );

        deleteSubject(subjectid);
        return "";
    }


    DEF_HANDLER(Subject::getGroups) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto subjectId = params.get<Id>("subject_id");
        getById(subjectId, txn);

        return toJsonList<Group>(
            txn.exec_params(
                "SELECT * FROM subject.get_groups($1)",
                subjectId
            )
        )
        .dump();
    }
    

    DEF_HANDLER(Subject::getTeachers) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto subjectId = params.get<Id>("subject_id");
        getById(subjectId, txn);

        return toJsonList<Subject>(
            txn.exec_params(
                "SELECT * FROM subject.get_teachers($1)",
                subjectId
            )
        )
        .dump();
    }


    DEF_HANDLER(User::Teacher::getSubjects) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto teacher = getById(
            params.get<Id>("teacher_id"),
            txn
        );

        if (teacher.role() != Roles::teacher) {
            throw BadRequest("user with id = %d is not a teacher"_fmt % teacher.id);
        }

        return toJsonList<Subject>(
            txn.exec_params(
                "SELECT * FROM user_.get_subjects_t($1)",
                teacher.id
            )
        )
        .dump();
    }
    
    
    DEF_HANDLER(User::Teacher::addSubject) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto teacher = getById(
            params.get<Id>("teacher_id"),
            txn
        );
        auto subjectId = params.get<Id>("subject_id");

        if (teacher.role() != Roles::teacher) {
            throw BadRequest("user with id = %d is not a teacher"_fmt % teacher.id);
        }

        auto addSubject = Execution(
            txn,
            "CALL user_.add_subject_t($1, $2)"
        ).addException(
            23503,
            NotFound("subject with id = %d"_fmt % subjectId)
        );

        addSubject(teacher.id, subjectId);
        return "";
    }


    DEF_HANDLER(User::Teacher::deleteSubject) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto teacher = getById(
            params.get<Id>("teacher_id"),
            txn
        );
        auto subjectId = params.get<Id>("subject_id");
        
        Subject::getById(subjectId, txn);

        txn.exec_params(
            "CALL user_.delete_subject_t($1, $2);",
            teacher.id,
            subjectId
        );

        return "";
    }


    DEF_HANDLER(User::Student::getTestsResults) {
        auto studentId = params.get<Id>("student_id");

        auto user = User::authentication(request, txn);
        user.authorize({
            Roles::teacher,
            User::IMyself{
                studentId,
                Roles::student
            }
        });

        return Test::filterResults(
            0,
            studentId,
            user,
            request,
            txn
        ).dump();
    }


    #define GET(field) field(get<decltype(field)>(ref, #field))

    GTS::GTS(pqxx::result::reference const& ref)
        : GET(id)
        , GET(group_id)
        , GET(teacher_id)
        , GET(subject_id)
    {}

    #undef GET


    GTS::GTS(pqxx::result const& res)
        : GTS(getRow(res))
    {}


    #define GET(field) field(get<decltype(field)>(j, #field))
    #define GET_OR(field, other) field(getOr<decltype(field)>(j, #field, other))
    
    GTS::GTS(nlohmann::json const& j)
        : GET_OR(id, 0)
        , GET(group_id)
        , GET(teacher_id)
        , GET(subject_id)
    {}

    #undef GET_OR
    #undef GET


    #define SET(field) {#field, field}

    json GTS::toJson() const {
        return json {
            SET(id),
            SET(group_id),
            SET(teacher_id),
            SET(subject_id)
        };
    }

    #undef SET


    DEF_HANDLER(GTS::post) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto gts = GTS(json::parse(request.body()));

        Group::getById(gts.group_id, txn);
        User::getById(gts.teacher_id, txn);
        Subject::getById(gts.subject_id, txn);

        auto post = Execution(
            txn,
            "SELECT * FROM gts.post($1, $2, $3);"
        ).addException(
            10001,
            NotFound(
                "connection between teacher (id=%d) and subject (id=%s)"_fmt
                % gts.teacher_id
                % gts.subject_id
            )
        ).addException(
            10002,
            NotFound(
                "connection between group (id=%d) and subject (id=%s)"_fmt
                % gts.group_id
                % gts.subject_id
            )
        ).addException(
            23505,
            Conflict(
                "connection between group (id=%d), teacher (id=%d) and subject (id=%s)"_fmt
                % gts.group_id
                % gts.teacher_id
                % gts.subject_id
            )
        );

        auto id = get<Id>(
            post(
                gts.group_id,
                gts.teacher_id,
                gts.subject_id
            ),
            "id"
        );
        return json{{"id", id}}.dump();
    }


    DEF_HANDLER(GTS::delete_) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        auto gts = getById(
            params.get<Id>("gts_id"),
            txn
        );

        txn.exec_params(
            "CALL gts.delete($1);",
            gts.id
        );

        return "";
    }


    DEF_HANDLER(GTS::getSome) {
        User::authentication(request, txn).authorize(
            Roles::admin
        );

        Queries queries(request);

        return toJsonList<GTS>(
            txn.exec_params(
                "SELECT * FROM gts.get_some($1, $2, $3);",
                stoi(queries.getOr("group_id", "0")),
                stoi(queries.getOr("teacher_id", "0")),
                stoi(queries.getOr("subject_id", "0"))
            )
        ).dump();
    }


    #define GET(field) field(get<decltype(field)>(ref, #field))

    Test::Test(pqxx::result::reference const& ref)
        : GET(id)
        , GET(teacher_subject_id)
        , GET(name)
        , GET(description)
        , GET(questions_count)
        , GET(max_points)
        , GET(attempts_limit)
        , GET(final_attempt_is)
        , GET(show_previous_answers)
        , GET(show_results_details)
        , GET(only_for_my_groups)
        , GET(time_limit)
        , GET(available_from)
        , GET(available_until)
    {}

    #undef GET


    Test::Test(pqxx::result const& res)
        : Test(getRow(res))
    {}


    #define GET(field) field(get<decltype(field)>(j, #field))
    #define GET_OR(field, other) field(getOr<decltype(field)>(j, #field, other))
    
    Test::Test(nlohmann::json const& j)
        : GET(name)
        , GET(description)
        , GET_OR(questions_count, 0)
        , GET_OR(max_points, 0)
        , GET(attempts_limit)
        , GET(final_attempt_is)
        , GET(show_previous_answers)
        , GET(show_results_details)
        , GET(only_for_my_groups)
        , GET(time_limit)
        , GET(available_from)
        , GET(available_until)
    {}

    #undef GET_OR
    #undef GET


    #define SET(field) {#field, field}

    json Test::toJson() const {
        return json {
            SET(id),
            SET(teacher_subject_id),
            SET(name),
            SET(description),
            SET(questions_count),
            SET(attempts_limit),
            SET(final_attempt_is),
            SET(show_previous_answers),
            SET(show_results_details),
            SET(only_for_my_groups),
            SET(time_limit),
            SET(available_from),
            SET(available_until)
        };
    }

    #undef SET

    void Test::checkTimePeriod() const {
        auto from = parseTimestamp(available_from);
        auto until = parseTimestamp(available_until);
        auto now = system_clock::now();

        if (now < from or until < now) {
            throw Conflict("на данный момент тест не доступен (GONE добавь)");
        }
    }


    void Test::checkDuration(Attempt const& attempt, Timestamp const& now) const {
        auto start = parseTimestamp(attempt.start);
        auto timeDiff = duration_cast<minutes>(now - start).count();

        if (timeDiff > time_limit + 2) {
            throw Conflict("время вышло (GONE добавь)");
        }
    }


    void Attempt::checkOwner(User const& student) const {
        if (student_id != student.id) {
            throw NotEnoughRights("студент не начинал этой попытки");
        }
    }


    void Test::chechAnswersCnt(int count) const {
        if (count != questions_count) {
            throw BadRequest("неверное количество ответовююююю");
        }
    }


    void Test::attemptFinish(Id attemptId, Timestamp const& now, Transaction& txn) const {
        txn.exec_params(
            "CALL attempt.finish($1, $2);",
            attemptId,
            strTime(now)
        );
    }


    void Test::toAnswer(Answer answer, Id attemptId, Transaction& txn) {
        auto question = Question::getById(
            answer.question_id,
            txn
        );

        auto postAnswer = Execution(
            txn,
            "SELECT * FROM test.post_answer($1, $2, $3);"
        ).addException(
            50000,
            Conflict("попытка (id=%d) уже была завершена"_fmt % attemptId)
        );

        auto res = postAnswer(
            question.getImpl().id,
            attemptId,
            answer.answer.dump()
        );

        answer.id = get<Id>(res, "id");
        auto result = question.checkAnswer(answer);

        txn.exec_params(
            "SELECT * FROM test.post_answer_result($1, $2, $3, $4);",
            result.answer_id,
            result.percentage,
            result.points,
            result.details.dump()
        );
    }


    json Test::filterResults(Id testId, Id studentId, User const& user, Request const& request, Transaction& txn) {
        Queries queries(request);

        auto groupId = stoi(queries.getOr("group_id", "0"));
        auto teacherId = stoi(queries.getOr("teacher_id", "0"));
        auto subjectId = stoi(queries.getOr("subject_id", "0"));

        
        return toJsonList<TestResult>(
            txn.exec_params(
                "SELECT * FROM test.filter_results($1, $2, $3, $4, $5);",
                testId,
                studentId,
                groupId,
                (user.role() == Roles::teacher ? user.id : teacherId),
                subjectId
            )
        );
    }


    DEF_HANDLER(Test::getSome) {
        auto teacher = User::authentication(request, txn);
        teacher.authorize(Roles::teacher);

        Queries queries(request);
        auto j = json::parse(request.body());

        return toJsonList<Test>(
            txn.exec_params(
                "SELECT * FROM test.get_some($1, $2, $3, $4, $5);",
                stoi(queries.getOr("group_id", "0")),
                teacher.id,
                stoi(queries.getOr("subject_id", "0")),
                getOr(j, "start_range", "[,]"s),
                getOr(j, "finish_range", "[,]"s)
            )
        ).dump();
    }


    DEF_HANDLER(Test::getOne) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        return getById(
            params.get<Id>("test_id"),
            txn
        )
        .toJson().dump();
    }

    
    json Test::getFull_(Id testId, Role role, Transaction& txn) {
        auto j = getById(testId, txn).toJson();
        j["questions"] = QuestionTable::getByTestId(testId, role, txn);

        return j;
    }


    DEF_HANDLER(Test::getQuestions) {
        User::authentication(request, txn).authorize({
            Roles::teacher
        });

        return QuestionTable::getByTestId(
            params.get<Id>("test_id"),
            Roles::teacher,
            txn
        ).dump(); 
    }


    DEF_HANDLER(Test::getFull) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        return getFull_(
            params.get<Id>("test_id"),
            Roles::teacher,
            txn
        )
        .dump();
    }


    DEF_HANDLER(Test::getGroups) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        getById(testId, txn);

        return toJsonList<Group>(
            txn.exec_params(
                "SELECT * FROM test.avail_groups($1);",
                testId
            )
        )
        .dump();
    }


    DEF_HANDLER(Test::getStudents) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        auto groupId = Queries(request).getOr("group_id", "0");
        getById(testId, txn);

        return toJsonList<User>(
            txn.exec_params(
                "SELECT * FROM test.get_students($1, $2)",
                testId,
                groupId
            )
        )
        .dump();
    }


    DEF_HANDLER(Test::getResults) {
        auto teacher = User::authentication(request, txn);
        teacher.authorize(Roles::teacher);

        Queries queries(request);

        auto testId = params.get<Id>("test_id");
        getById(testId, txn);

        return Test::filterResults(
            testId,
            0,
            teacher,
            request,
            txn
        ).dump();
    }

    
    DEF_HANDLER(Test::getStudentResult) {
        auto testId = params.get<Id>("test_id");
        auto studentId = params.get<Id>("student_id");

        auto user = User::authentication(request, txn);
        user.authorize({
            Roles::teacher,
            User::IMyself{
                studentId,
                Roles::student
            }
        });
        
        Test::getById(testId, txn);
        User::getById(studentId, txn);

        return Test::filterResults(
            testId,
            0,
            user,
            request,
            txn
        ).dump();
    }


    DEF_HANDLER(Test::getStudentAttempts) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        auto studentId = params.get<Id>("student_id");
        
        Test::getById(testId, txn);
        User::getById(studentId, txn);

        return toJsonList<Attempt>(
            txn.exec_params(
                "SELECT * FROM attempt.get($1, $2);",
                testId,
                studentId
            )
        )
        .dump();
    }


    DEF_HANDLER(Test::getStudentOneAttempt) {
        auto testId = params.get<Id>("test_id");
        auto studentId = params.get<Id>("student_id");
        auto attemptNumber = params.get<Id>("attempt_number");

        User::authentication(request, txn).authorize({
            Roles::teacher,
            User::IMyself{
                studentId,
                Roles::student
            }
        });

        Test::getById(testId, txn);
        User::getById(studentId, txn);

        return Attempt(
            txn.exec_params(
                "SELECT * FROM attempt.get($1, $2, $3);",
                testId,
                studentId,
                attemptNumber
            )
        )
        .toJson().dump();;
    }


    DEF_HANDLER(Test::getStudentOneAnswers) {
        auto testId = params.get<Id>("test_id");
        auto studentId = params.get<Id>("student_id");
        auto attemptNumber = params.get<Id>("attempt_number");

        auto user = User::authentication(request, txn);
        user.authorize({
            Roles::teacher,
            User::IMyself{
                studentId,
                Roles::student
            }
        });

        Test::getById(testId, txn);
        User::getById(studentId, txn);

        return toJsonList<Answer>(
            txn.exec_params(
                "SELECT * FROM attempt.get_answers($1, $2, $3, $4);",
                testId,
                studentId,
                attemptNumber,
                user.role() == Roles::student
            )
        )
        .dump();
    }


    DEF_HANDLER(Test::getStudentOneResults) {
        auto testId = params.get<Id>("test_id");
        auto studentId = params.get<Id>("student_id");
        auto attemptNumber = params.get<Id>("attempt_number");

        auto user = User::authentication(request, txn);
        user.authorize({
            Roles::teacher,
            User::IMyself{
                studentId,
                Roles::student
            }
        });

        Test::getById(testId, txn);
        User::getById(studentId, txn);

        return toJsonList<AnswerResult>(
            txn.exec_params(
                "SELECT * FROM attempt.get_results($1, $2, $3, $4);",
                testId,
                studentId,
                attemptNumber,
                user.role() == Roles::student
            )
        )
        .dump();
    }


    DEF_HANDLER(Test::addIgnoredGroup) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        auto groupId = params.get<Id>("group_id");

        Test::getById(testId, txn);
        Group::getById(groupId, txn);

        txn.exec_params(
            "CALL test.add_ignored_group($1, $2);",
            testId,
            groupId
        );
        return "";
    }


    DEF_HANDLER(Test::addIgnoredStudent) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        auto studentId = params.get<Id>("student_id");

        Test::getById(testId, txn);
        User::getById(studentId, txn);

        txn.exec_params(
            "CALL test.add_ignored_student($1, $2);",
            testId,
            studentId
        );
        return "";
    }


    DEF_HANDLER(Test::deleteIgnoredGroup) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        auto groupId = params.get<Id>("group_id");

        Test::getById(testId, txn);
        Group::getById(groupId, txn);

        txn.exec_params(
            "CALL test.delete_ignored_group($1, $2);",
            testId,
            groupId
        );
        return "";
    }


    DEF_HANDLER(Test::deleteIgnoredStudent) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        auto studentId = params.get<Id>("student_id");

        Test::getById(testId, txn);
        User::getById(studentId, txn);

        txn.exec_params(
            "CALL test.delete_ignored_student($1, $2);",
            testId,
            studentId
        );
        return "";
    }


    DEF_HANDLER(Test::delete_) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        getById(testId, txn);

        Queries queries(request);
        
        if (queries.getOr("cascade", "n") == "y") {
            txn.exec_params("CALL test.delete_dependencies($1);", testId);
        }

        auto deleteTest = Execution(
            txn,
            "CALL test.delete($1);"
        ).addException(
            23503,
            BadRequest("невозможно удалить тест, который пытались решить")
        );

        deleteTest(testId);
        return "";
    }


    DEF_HANDLER(Test::deleteQuestion) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        auto questionId = params.get<Id>("question_id");
        
        Test::getById(testId, txn);
        Question::getById(questionId, txn);

        txn.exec_params(
            "CALL test.delete_question($1);",
            questionId
        );
        return "";
    }


    DEF_HANDLER(Test::addQuestion) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        Test::getById(testId, txn);

        QuestionTable question(json::parse(request.body()));
        
        return json{
            {"question_id", question.post(testId, txn)}
        }
        .dump();
    }


    DEF_HANDLER(Test::post) {
        auto teacher = User::authentication(request, txn);
        teacher.authorize(Roles::teacher);

        auto j = json::parse(request.body());
        auto subjectId = get<Id>(j, "subject_id");

        Subject::getById(subjectId, txn);
        Test test(j);

        auto res = txn.exec_params(
            "SELECT * FROM test.post("
                "$1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $11, $12"
            ");",
            teacher.id,
            subjectId,
            test.name,
            test.description,
            test.attempts_limit,
            test.final_attempt_is,
            test.show_previous_answers,
            test.show_results_details,
            test.only_for_my_groups,
            test.time_limit,
            test.available_from,
            test.available_until
        );

        auto id = get<Id>(res, "id");

        if (j.find("questions") != j.end()) {
            for (auto& jq : get<json>(j, "questions")) {
                QuestionTable(jq).post(id, txn);
            }
        }
        
        return json{
            {"test_id", id}
        }
        .dump();
    }


    DEF_HANDLER(Test::addAttempt) {
        auto student = User::authentication(request, txn);
        student.authorize(Roles::student);

        auto testId = params.get<Id>("test_id");
        auto test = Test::getById(testId, txn);
        test.checkTimePeriod();

        auto newAttempt = Execution(
            txn,
            "SELECT * FROM test.new_attempt($1, $2, $3);"
        ).addException(
            50000,
            Conflict("закончились попытки")
        ).addException(
            50001,
            NotEnoughRights(
                "тест (id=%d) недоступен для этого студента (id=%d)"_fmt
                % testId
                % student.id
            )
        );

        auto id = get<Id>(
            newAttempt(
                testId,
                student.id,
                strTime(system_clock::now())
            ),
            "id"
        );
        
        return json{
            {"attempt_id", id},
            {"test", getFull_(testId, Roles::student, txn)}
        }
        .dump();
    }


    DEF_HANDLER(Test::addAnswers) {
        auto student = User::authentication(request, txn);
        student.authorize(Roles::student);

        auto j = json::parse(request.body());
        auto answers = get<json>(j, "answers");

        auto test = Test::getById(
            params.get<Id>("test_id"),
            txn
        );
        auto attempt = Attempt::getById(
            get<Id>(j, "attempt_id"),
            txn
        );

        auto now = system_clock::now();

        attempt.checkOwner(student);
        test.checkDuration(attempt, now);
        test.chechAnswersCnt(answers.size());

        for (auto& ja : answers) {           
            toAnswer(Answer{ja}, attempt.id, txn);
        }

        test.attemptFinish(attempt.id, now, txn);
        return "";
    }


    DEF_HANDLER(Test::putTest) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        Test test(json::parse(request.body()));

        auto res = txn.exec_params(
            "SELECT * FROM test.put("
                "$1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $11"
            ");",
            test.id,
            test.name,
            test.description,
            test.attempts_limit,
            test.final_attempt_is,
            test.show_previous_answers,
            test.show_results_details,
            test.only_for_my_groups,
            test.time_limit,
            test.available_from,
            test.available_until
        );

        return "";
    }


    DEF_HANDLER(Test::putQuestion) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        auto questionId = params.get<Id>("question_id");

        Test::getById(testId, txn);
        Question::getById(questionId, txn);

        QuestionTable question(json::parse(request.body()));

        txn.exec_params(
            "CALL question.put($1, $2, $3, $4, $5);",
            questionId,
            question.question_text,
            question.specification.dump(),
            question.right_answer.dump(),
            question.max_points
        );

        return "";
    }


    DEF_HANDLER(Test::changeTestForMyGroup) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        Test::getById(testId, txn);

        txn.exec_params(
            "CALL test.patch_for_all($1, $2);",
            testId,
            get<bool>(
                json::parse(request.body()),
                "only_for_my_groups"
            )
        );

        return "";
    }


    DEF_HANDLER(Test::changeQuestionPoints) {
        User::authentication(request, txn).authorize(
            Roles::teacher
        );

        auto testId = params.get<Id>("test_id");
        auto questionId = params.get<Id>("question_id");

        Test::getById(testId, txn);
        Question::getById(questionId, txn);

        txn.exec_params(
            "CALL test.patch_question_points($1, $2);",
            questionId,
            get<double>(
                json::parse(request.body()),
                "max_points"
            )
        );

        return "";
    }


    DEF_HANDLER(Attempt::getOne) {
        auto attempt = getById(
            params.get<Id>("attempt_id"),
            txn
        );

        User::authentication(request, txn).authorize({
            Roles::teacher,
            User::IMyself{
                attempt.student_id,
                Roles::student
            }
        });

        return attempt.toJson().dump();
    }


    DEF_HANDLER(Attempt::getAnswers) {
        auto attempt = getById(
            params.get<Id>("attempt_id"),
            txn
        );

        auto user = User::authentication(request, txn);
        user.authorize({
            Roles::teacher,
            User::IMyself{
                attempt.student_id,
                Roles::student
            }
        });

        return toJsonList<Answer>(
            txn.exec_params(
                "SELECT * FROM attempt.get_answers($1, $2);",
                attempt.id,
                user.role() == Roles::student
            )
        )
        .dump();
    }


    DEF_HANDLER(Attempt::getResults) {
        auto attempt = getById(
            params.get<Id>("attempt_id"),
            txn
        );

        auto user = User::authentication(request, txn);
        user.authorize({
            Roles::teacher,
            User::IMyself{
                attempt.student_id,
                Roles::student
            }
        });

        return toJsonList<AnswerResult>(
            txn.exec_params(
                "SELECT * FROM attempt.get_results($1, $2);",
                attempt.id,
                user.role() == Roles::student
            )
        )
        .dump();
    }




    AnswerResult MultipleChoice::checkAnswer(Answer const& answer) const {
        auto userLabels = answer.answer.get<vector<int>>();
        auto rightLabels = right_answer.get<vector<int>>();

        AnswerResult res;
        long rightsCnt = 0;

        for (auto label : userLabels) {
            auto right = has(rightLabels, label);

            if (right) {
                ++rightsCnt;
            }

            res.details.push_back({label, right});
        }

        if (get<bool>(specification, "minus_for_incorrect")) {
            auto incorrect = rightLabels.size() - rightsCnt;
            rightsCnt -= incorrect;
        }

        res.answer_id = answer.id;
        res.percentage = rightsCnt / (double) rightLabels.size();
        res.points = max_points * res.percentage;

        return res;
    }


    #define GET(field) field(get<decltype(field)>(ref, #field))
    
    AnswerResult::AnswerResult(pqxx::result::reference const& ref)
        : GET(id)
        , GET(answer_id)
        , GET(percentage)
        , GET(points)
        , details(
            json::parse(getOr(ref, "details", ""s))
        )
    {}
    
    #undef GET
    

    AnswerResult::AnswerResult(pqxx::result const& res)
        : AnswerResult(getRow(res))
    {}
        

    #define GET(field) field(get<decltype(field)>(j, #field))
    #define GET_OR(field, other) field(getOr<decltype(field)>(j, #field, other))
    
    AnswerResult::AnswerResult(nlohmann::json const& j)
        : GET(answer_id)
        , GET(percentage)
        , GET(points)
        , GET(details)
    {}

    #undef GET_OR
    #undef GET


    #define SET(field) {#field, field}
    
    json AnswerResult::toJson() const {
        return {
            SET(id),
            SET(answer_id),
            SET(percentage),
            SET(points),
            SET(details)
        };
    }

    #undef GET


    #define GET(field) field(get<decltype(field)>(ref, #field))
    
    TestResult::TestResult(pqxx::result::reference const& ref)
        : GET(test_id)
        , GET(student_id)
        , GET(attempt_id)
        , GET(percentage)
        , GET(points)
    {}
    
    #undef GET
    

    TestResult::TestResult(pqxx::result const& res)
        : TestResult(getRow(res))
    {}
        

    #define GET(field) field(get<decltype(field)>(j, #field))
    #define GET_OR(field, other) field(getOr<decltype(field)>(j, #field, other))
    
    TestResult::TestResult(nlohmann::json const& j)
        : GET(test_id)
        , GET(student_id)
        , GET(attempt_id)
        , GET(percentage)
        , GET(points)
    {}

    #undef GET_OR
    #undef GET


    #define SET(field) {#field, field}
    
    json TestResult::toJson() const {
        return {
            SET(test_id),
            SET(student_id),
            SET(attempt_id),
            SET(percentage),
            SET(points)
        };
    }

    #undef GET


    #define GET(field) field(get<decltype(field)>(ref, #field))
    #define GET_OR(field, other) field(getOr<decltype(field)>(j, #field, other))
    
    Answer::Answer(pqxx::result::reference const& ref)
        : GET(id)
        , GET(question_id)
        , GET(attempt_id)
        , answer(
            json::parse(get(ref, "answer"))
        )
    {}
    
    #undef GET_OR
    #undef GET


    #define GET(field) field(get<decltype(field)>(ref, #field))
    #define GET_OR(field, other) field(getOr<decltype(field)>(j, #field, other))
    
    Answer::Answer(nlohmann::json const& ref)
        : GET(question_id)
        , GET(answer)
    {}
    
    #undef GET_OR
    #undef GET
    

    Answer::Answer(pqxx::result const& res)
        : Answer(getRow(res))
    {}
        

    #define SET(field) {#field, field}

    json Answer::toJson() const {
        return {
            SET(id),
            SET(question_id),
            SET(attempt_id),
            SET(answer)
        };
    }

    #undef SET


    #define GET(field) field(get<decltype(field)>(ref, #field))
    #define GET_OR(field, other) field(getOr<decltype(field)>(ref, #field, other))
    
    Attempt::Attempt(pqxx::result::reference const& ref)
        : GET_OR(id, 0)
        , GET_OR(student_id, 0)
        , GET_OR(test_id, 0)
        , GET(number)
        , GET(points)
        , GET(start)
        , GET_OR(finish, "")
    {}
    
    #undef GET_OR
    #undef GET
    

    Attempt::Attempt(pqxx::result const& res)
        : Attempt(getRow(res))
    {}
        

    #define SET(field) {#field, field}

    json Attempt::toJson() const {
        return {
            SET(points),
            SET(number),
            SET(start),
            SET(finish)
        };
    }

    #undef SET

    #define GET(field) field(get<decltype(field)>(ref, #field))
    
    QuestionTable::QuestionTable(pqxx::result::reference const& ref)
        : GET(id)
        , GET(type_id)
        , GET(test_id)
        , GET(number)
        , GET(max_points)
        , GET(question_text)
        , specification(
            json::parse(get(ref, "specification"))
        )
        , right_answer(
            json::parse(getOr(ref, "right_answer", "{}"s))
        )
    {}
    
    #undef GET
    

    QuestionTable::QuestionTable(pqxx::result const& res)
        : QuestionTable(getRow(res))
    {}
        

    #define GET(field) field(get<decltype(field)>(j, #field))
    #define GET_OR(field, other) field(getOr<decltype(field)>(j, #field, other))
    
    QuestionTable::QuestionTable(nlohmann::json const& j)
        : GET_OR(id, 0)
        , GET_OR(type_id, 0)
        , GET_OR(test_id, 0)
        , GET(max_points)
        , GET(question_text)
        , GET_OR(right_answer, {})
        , GET(specification)
    {}

    #undef GET_OR
    #undef GET


    #define SET(field) {#field, field}

    json QuestionTable::toJson() const {
        return {
            SET(id),
            SET(type_id),
            SET(test_id),
            SET(number),
            SET(max_points),
            SET(question_text),
            SET(specification),
            SET(right_answer)
        };
    }

    #undef SET

    json QuestionTable::getByTestId(Id testId, Role role, Transaction& txn) {
        auto res = [&]{
            if (role == Roles::teacher) {
                return txn.exec_params(
                    "SELECT * FROM test.get_questions_full($1);",
                    testId
                );
            } else {
                return txn.exec_params(
                    "SELECT * FROM test.get_questions($1);",
                    testId
                );
            }
        }();

        return toJsonList<QuestionTable>(res);
    }


    Id QuestionTable::post(Id testId, Transaction& txn) const {
        auto add = Execution(
            txn,
            "SELECT * FROM test.post_question($1, $2, $3, $4, $5, $6);"
        ).addException(
            23503,
            NotFound("question_type with id = %d"_fmt % type_id)
        ).addException(
            23514,
            BadRequest("max_points=%d, but must be >= 0"_fmt % max_points)
        );

        auto res = add(
            type_id,
            testId,
            question_text,
            specification.dump(),
            right_answer.dump(),
            max_points
        );
        
        return get<Id>(res.front(), "id");
    }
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

void setHandlers(AppLogic::HandlerManager& manager) {
    using http::verb;
    using namespace AppLogic;
    using Set = HandlerManager::HandlerSetter;

    #define SET(resource, ...) Set{__VA_ARGS__}.forResource(resource, manager);

    SET(
        "/auth",
            {verb::post, User::auth}
    )
    SET(
        "/users",
            {verb::get, User::getAll},
            {verb::post, User::post}
    )
    SET(
        "/users/{user_id}",
            {verb::get, User::getByIdR},
            {verb::delete_, User::delete_}
    )
    SET(
        "/users/{user_id}/password",
            {verb::patch, User::changePassword}
    )
    SET(
        "/users/{user_id}/fullname",
            {verb::patch, User::changeFullname}
    )
    SET(
        "/users/{user_id}/password",
            {verb::patch, User::changeRole}
    )


    SET(
        "/faculties",
            {verb::get, Faculty::getAll},
            {verb::post, Faculty::post}
    )
    SET(
        "/faculties/{faculty_id}",
            {verb::delete_, Faculty::delete_}
    )
    SET(
        "/faculties/{faculty_id}/name",
            {verb::patch, Faculty::patchName}
    )
    SET(
        "/faculties/{faculty_id}/groups",
            {verb::get, Faculty::getGroups}
    )


    SET(
        "/groups",
            {verb::get, Group::getAll},
            {verb::post, Group::post}
    )
    SET(
        "/groups/{group_id}",
            {verb::get, Group::getOne},
            {verb::delete_, Group::delete_}
    )
    SET(
        "/groups/{group_id}/students",
            {verb::get, Group::getStudents}
    )
    SET(
        "/groups/{group_id}/name",
            {verb::patch, Group::patchName}
    )
    SET(
        "/groups/{group_id}/subjects",
            {verb::get, Group::getSubjects}
    )
    SET(
        "/groups/{group_id}/subjects/{subject_id}",
            {verb::post, Group::addSubject},
            {verb::delete_, Group::deleteSubject}
    )
    SET(
        "/groups/{group_id}/students/{student_id}",
            {verb::post, Group::addStudent},
            {verb::delete_, Group::deleteStudent},
    )


    SET(
        "/subjects",
            {verb::get, Subject::getAll},
            {verb::post, Subject::post}
    )
    SET(
        "/subjects/{subject_id}",
            {verb::get, Subject::getOne},
            {verb::delete_, Subject::delete_}
    )
    SET(
        "/subjects/{subject_id}/name",
            {verb::patch, Subject::patchName}
    )
    SET(
        "/subjects/{subject_id}/description",
            {verb::patch, Subject::patchDescription}
    )
    SET(
        "/subjects/{subject_id}/groups",
            {verb::get, Subject::getGroups}
    )
    SET(
        "/subjects/{subject_id}/teachers",
            {verb::get, Subject::getTeachers}
    )


    SET(
        "/teachers/{teacher_id}/subjects",
            {verb::get, User::Teacher::getSubjects}
    )
    SET(
        "/teachers/{teacher_id}/subjects/{subject_id}",
            {verb::post, User::Teacher::addSubject},
            {verb::delete_, User::Teacher::deleteSubject}
    )

    SET(
        "/students/{student_id}/results",
            {verb::get, User::Student::getTestsResults}
    )

    SET(
        "/gts",
            {verb::post, GTS::post},
            {verb::get, GTS::getSome}
    )
    SET(
        "/gts/{gts_id}",
            {verb::delete_, GTS::delete_}
    )

    SET(
        "/tests",
            {verb::get, Test::getSome},
            {verb::post, Test::post}
    )
    SET(
        "/tests/{test_id}",
            {verb::get, Test::getOne},
            {verb::put, Test::putTest},
            {verb::delete_, Test::delete_}
    )
    SET(
        "/tests/{test_id}/questions",
            {verb::get, Test::getQuestions},
            {verb::post, Test::addQuestion}
    )
    SET(
        "/tests/{test_id}/full",
            {verb::get, Test::getFull}
    )
    SET(
        "/tests/{test_id}/groups",
            {verb::get, Test::getGroups}
    )
    SET(
        "/tests/{test_id}/students",
            {verb::get, Test::getStudents}
    )
    SET(
        "/tests/{test_id}/results",
            {verb::get, Test::getResults}
    )
    SET(
        "/tests/{test_id}/students/attempts",
            {verb::post, Test::addAttempt}
    )
    SET(
        "/tests/{test_id}/students/answers",
            {verb::post, Test::addAnswers}
    )
    SET(
        "/tests/{test_id}/students/{student_id}/results",
            {verb::get, Test::getStudentResult}
    )
    SET(
        "/tests/{test_id}/students/{student_id}/attempts",
            {verb::get, Test::getStudentAttempts}
    )
    SET(
        "/tests/{test_id}/students/{student_id}/attempts/{attempt_number}",
            {verb::get, Test::getStudentOneAttempt}
    )
    SET(
        "/tests/{test_id}/students/{student_id}/answers/{attempt_number}",
            {verb::get, Test::getStudentOneAnswers}
    )
    SET(
        "/tests/{test_id}/students/{student_id}/results/{attempt_number}",
            {verb::get, Test::getStudentOneResults}
    )
    SET(
        "/tests/{id}/groups/{id}/ignore",
            {verb::post, Test::addIgnoredGroup}
    )
    SET(
        "tests/{id}/students/{id}/ignor",
            {verb::post, Test::addIgnoredStudent}
    )


    SET(
        "/attempts/{attempt_id}",
            {verb::get, Attempt::getOne}
    )
    SET(
        "/attempts/{attempt_id}/answers",
            {verb::get, Attempt::getAnswers}
    )
    SET(
        "/attempts/{attempt_id}/results",
            {verb::get, Attempt::getResults}
    )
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
    setHandlers(handleManager);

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

    cout << AppLogic::Roles::admin.id() << " "
         << AppLogic::Roles::student.id() << " "
         << AppLogic::Roles::teacher.id() << " ";
    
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