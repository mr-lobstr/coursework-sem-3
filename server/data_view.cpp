#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <pqxx/pqxx>
#include <nlohmann/json.hpp>
#include "./runtime_exception.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

enum SqlTypes {
    Bool = 16,
    Int2 = 21,
    Int4 = 23,
    Int8 = 20,
    Float4 = 700,
    Float8 = 701,
    Json = 114,
    JsonB = 3802
};


json toJson(pqxx::field const& f) try {
    if (f.is_null()) {
        return nullptr;
    }

    switch (f.type()) {
    case Bool:
        return f.as<bool>();

    case Int2:
    case Int4:
    case Int8:
        return f.as<int64_t>();

    case Float4:
    case Float8:
        return f.as<long double>();
    
    case Json:
    case JsonB:
        return json::parse(f.c_str());
    
    default:
        return f.c_str();
    }
} catch (conversion_error const&) {
    return f.c_str();
}


void paramsAppend(params& ps, field const& f) try {
    if (f.is_null()) {
        ps.append(nullptr);
    }

    switch (f.type()) {
    case Bool:
        ps.append(f.as<bool>());

    case Int2:
    case Int4:
    case Int8:
    ps.append(f.as<int64_t>());

    case Float4:
    case Float8:
        ps.append(f.as<long double>());
    
    case Json:
    case JsonB:
        return ps.append(f.c_str());
    
    default:
        ps.append(f.c_str());
    }
} catch (conversion_error const&) {
    ps.append(f.c_str());
}

void paramsAppend(params& ps, json const& j) try {
    if (j.is_null()) {
        ps.append(nullptr);
    } else if (j.is_boolean()) {
        ps.append(j.get<bool>());
    } else if (j.is_number_integer()) {
        ps.append(j.get<int64_t>());
    } else if (j.is_number_unsigned()) {
        ps.append(j.get<uint64_t>());
    } else if (j.is_number_float()) {
        ps.append(j.get<long double>());
    } else if (j.is_string()) {
        ps.append(j.get<string>());
    }
} catch (json::type_error const&) {
    ps.append(nullptr);
}

using ColumnsNames = std::vector<std::string>;

struct UnknownField
    : public Runtime
{
    explicit UnknownField(std::string_view sourceType, std::string_view fieldName)
        : Runtime{R"(unknown field in object data (%s): "%s")", sourceType, fieldName}
    {}
};

class DataAsJson {
    using Json = nlohmann::json;

public:
    DataAsJson() noexcept = default;

    template <
        class... Ts,
        typename=std::enable_if_t<std::is_constructible_v<Json, Ts...>>
    >
    DataAsJson(Ts&&... ts)
        : j(std::forward<Ts>(ts)...)
    {
        if (not j.is_object()) {
            throw Runtime(R"(JSON contains %s, not the object)", j.type_name());
        }
    }

    template <class T>
    T get(std::string_view field) const try {
        return rawGet(field).get<T>();
    } catch (nlohmann::json::type_error const& e) {
        throw Runtime(Runtime(R"(source field "%s": %s)", field, e.what()));
    }

    template <class T>
    T get(std::string_view field, T default_) const try {
        return get<T>(field);
    } catch (UnknownField const&) {
        return default_;
    }

    Json const& rawGet(std::string_view field) const {
        if (auto it = j.find(field); it != j.end()) {
            return *it;
        }
        throw UnknownField("JSON", field);
    }

    using ColNamesAndParams = std::pair<ColumnsNames, pqxx::params>;

    std::pair<ColumnsNames, pqxx::params> toNamesParams() const {
        ColumnsNames names{};
        params params{};

        for (auto item : j.items()) {
            names.emplace_back(item.key());
            paramsAppend(params, item.value());
        }
        return {names, params};
    }

    pqxx::params tryToParams(ColumnsNames const& names) const {
        pqxx::params params{};

        for (auto const& name : names) {
            paramsAppend(params, rawGet(name));
        }
        return params;
    }

    pqxx::params toParams(ColumnsNames const& names) const {
        pqxx::params params{};

        for (auto const& name : names) {
            try {
                paramsAppend(params, rawGet(name));
            } catch (UnknownField const&) {
                params.append(nullptr);
            }
        }
        return params;
    }

private:
    nlohmann::json j{};
};

class DataAsRow {
public:
    DataAsRow() noexcept = default;

    DataAsRow(pqxx::row row)
        : row_{row}
    {
        for (size_t i = 0; i < row_.size(); ++i) {
            nameMap_.emplace(row_[i].name(), i);
        }
    }

    template <class T>
    T get(std::string_view field) const try {
        return rawGet(field).as<T>();
    } catch (pqxx::conversion_error const& e) {
        throw Runtime(R"(source field "%s": %s)", field, e.what());
    }

    template <class T>
    T get(std::string_view field, T default_) const try {
        return get<T>(field);
    } catch (UnknownField const&) {
       return default_;
    }

    pqxx::row::reference rawGet(std::string_view columnName) const {
        if (auto ind = find(columnName); ind != -1 ) {
            return row_[ind];
        }
        throw UnknownField{"Row", columnName};
    }

    nlohmann::json toJson() const {
        json j{};

        for (auto const& field : row_) {
            j[field.name()] = ::toJson(field);
        }
        return j;
    }

    using ColNamesAndParams = std::pair<ColumnsNames, pqxx::params>;

    ColNamesAndParams toNamesParams() const {
        ColumnsNames names{};
        params params{};

        for (auto const& field : row_) {
            names.emplace_back(field.name());
            paramsAppend(params, field);
        }
        return {names, params};
    }

    pqxx::params tryToParams(ColumnsNames const& names) const {
        params params{};

        for (auto const& name : names) {
            paramsAppend(params, rawGet(name));
        }
        return params;
    }

    pqxx::params toParams(ColumnsNames const& names) const {
        params params{};

        for (auto const& name : names) {
            if (auto ind = find(name); ind != -1 ) {
                paramsAppend(params, row_[ind]);
            } else {
                params.append(nullptr);
            }
        }
        return params;
    }

private:
    std::size_t find(std::string_view columnName) const {
        if (auto it = nameMap_.find(columnName); it != nameMap_.end()) {
            return it->second;
        }
        return -1;
    }

private:
    pqxx::row row_{};
    std::map<std::string_view, std::size_t> nameMap_{};
};

class DataView {
    using Data = std::variant<
        DataAsJson,
        DataAsRow
    >;

    enum SourceTypes {
        JSON,
        ROW
    };

public:
    template <
        class... Ts,
        typename=std::enable_if_t<std::is_constructible_v<Data, Ts...>>
    >
    DataView(Ts&&... ts) 
        : data_{std::forward<Ts>(ts)...}
    {}

    bool isJson() const noexcept {
        return data_.index() == JSON;
    }

    bool isRow() const noexcept {
        return data_.index() == ROW;
    }

    nlohmann::json toJson() const {
        return me<DataAsRow>().toJson();
    }

    void convertToJson() {
        if (not isJson()) {
            data_ = toJson();
        }
    }

    nlohmann::json const& jsonGet(std::string_view field) const {
        return me<DataAsJson>().rawGet(field);
    }

    pqxx::row::reference rowGet(std::string_view field) const {
        return me<DataAsRow>().rawGet(field);
    }

    template <class T>
    T get(std::string_view field) const {
        if (isJson()) {
            return me<DataAsJson>().get<T>(field);
        } else {
            return me<DataAsRow>().get<T>(field);
        }
    }

    template <class T>
    T get(std::string_view field, T default_) const {
        if (isJson()) {
            return me<DataAsJson>().get<T>(field, default_);
        } else {
            return me<DataAsRow>().get<T>(field, default_);
        }
    }

    using ColNamesAndParams = std::pair<ColumnsNames, pqxx::params>;

    ColNamesAndParams toNamesParams() const {
        if (isJson()) {
            return me<DataAsJson>().toNamesParams();
        } else {
            return me<DataAsRow>().toNamesParams();
        }
    }

    pqxx::params tryToParams(ColumnsNames const& names) const {
        if (isJson()) {
            return me<DataAsJson>().tryToParams(names);
        } else {
            return me<DataAsRow>().tryToParams(names);
        }
    }

    pqxx::params toParams(ColumnsNames const& names) const {
        if (isJson()) {
            return me<DataAsJson>().toParams(names);
        } else {
            return me<DataAsRow>().toParams(names);
        }
    }

private:
    template <class SType>
    SType& me() try {
        return std::get<SType>(data_);
    } catch(std::bad_variant_access const&) {
        throw Runtime{
            "data type isn`t %s",
            isJson() ? "JSON" : "Row"
        };
    }

    template <class SType>
    SType const& me() const try {
        return std::get<SType>(data_);
    } catch(std::bad_variant_access const&) {
        throw Runtime{
            "data type isn`t %s",
            isJson() ? "JSON" : "Row"
        };
    }

private:
    Data data_{};
};

#include <regex>
#include "./format_literal.hpp"
using namespace http_tools;

void validateColumnName(std::string const& colName) {
    static auto simpleName = R"([A-Za-z_]\w*)";
    static auto inBrackets = R"(\"([^"]|"")*\")";
    static regex r{("^(%s|%s)$"_fmt % simpleName % inBrackets).str()};

    if (not regex_match(colName, r)) {
        Runtime("unvalid column name: %s", colName);
    }
}

std::string columnsList(ColumnsNames const& colNames) {
    string res{};

    for (auto& colName : colNames) {
        validateColumnName(colName);
        res += colName + ",";
    }

    res.pop_back();
    return res;
}

std::string columnsList(std::initializer_list<std::string> const& initList) {
    string res{};

    for (auto& colName : initList) {
        validateColumnName(colName);
        res += colName + ",";
    }

    res.pop_back();
    return res;
}

std::string placeholdersList(size_t cnt) {
    string ret{};
    for (size_t i = 0; i < cnt; ++i) {
        ret += "$" + to_string(i+1) + ",";
    }
    ret.pop_back();
    return ret;
}

std::string columnsSettersList(ColumnsNames const& colNames) {
    string ret{};
    for (size_t i = 0; i < colNames.size(); ++i) {
        ret += colNames[i] + "=$" + to_string(i+1) + ",";
    }
    ret.pop_back();
    return ret;
}

auto querySelect_(std::string_view const& tableName, std::string_view where) {
    return "SELECT %s FROM %s WHERE %s;"_fmt % tableName % where;
}


class QueryPart {
public:
    QueryPart() noexcept = default;

    explicit
    QueryPart(std::string_view query)
        : query_{query}
    {
        query_.push_back(';');
    }

    explicit
    QueryPart(boost::format query)
        : QueryPart{query.str()}
    {}

protected:
    explicit
    QueryPart(pqxx::work& work)
        : pWork{&work}
    {}

public:
    operator std::string() && {
        return query_;
    }

    operator std::string_view() const & {
        return query_;
    }

    std::string_view popSemicolon() const & {
        string_view query{*this};
        query.remove_suffix(1);
        return query;
    }

    std::string popSemicolon() && {
        string query{*this};
        query.pop_back();
        return query;
    }

    template <class... Ts>
    pqxx::result operator()(Ts&&... ts) {
        return work().exec_params(query_, std::forward<Ts>(ts)...);
    }

    template <class... Ts>
    pqxx::result::reference exec1(Ts&&... ts) {
        return work().exec_params1(query_, std::forward<Ts>(ts)...);
    }

    pqxx::result operator()(pqxx::params params) {
        return work().exec_params(query_, params);
    }

    pqxx::result::reference exec1(pqxx::params params) {
        return work().exec_params1(query_, params);
    }

protected:
    void addPrefix(QueryPart const& prefix) {
        auto _ = prefix.query_.size();
        auto preQuery = prefix.query_;

        if (not preQuery.empty()) {
            query_.reserve(query_.size() + preQuery.size() + 1);
            query_.insert(query_.begin(), preQuery.begin(), preQuery.end());
            query_[preQuery.size()-1] = ' ';
        }

        pWork = prefix.pWork;
    }

    template <class Q, class... Ts>
    Q addPrefix(Ts&&... ts) const{
        Q q{std::forward<Ts>(ts)...};
        q.addPrefix(*this);
        return q;
    }

private:
    pqxx::work& work() {
        if (pWork) {
            return *pWork;
        }
        Runtime(R"(for query "%s", transaction object is not specified)", query_);
    }

private:
    std::string query_{};
    pqxx::work* pWork{nullptr};
};

#define NEXT_TOKEN(class_, method)                          \
    template <class... Ts>                                  \
    class_ method(Ts&&... ts) const {                       \
        return addPrefix<class_>(std::forward<Ts>(ts)...);  \
    }                                                       \

struct Where: public QueryPart {
    explicit
    Where(std::string_view where)
        : QueryPart{"WHERE %s"_fmt % where}
    {}

    Where(boost::format where)
        : Where{where.str()}
    {}

    template <class... Ts>
    Where(boost::format fmt, Ts&&... ts)
        : Where{ (fmt % ... % ts) }
    {}

    template <class... Ts>
    Where(std::string_view fmt, Ts&&... ts)
        : Where{
            boost::format{std::string{fmt}},
            std::forward<Ts>(ts)...
        }
    {}
};

struct From: public QueryPart {
    explicit
    From(std::string_view tableName)
        : QueryPart{"FROM %s"_fmt % tableName}
    {}

    NEXT_TOKEN(Where, where)
};

struct Select: public QueryPart {
    Select()
        : QueryPart {"SELECT *"}
    {}

    explicit
    Select(std::initializer_list<std::string> initList)
        : QueryPart {
            "SELECT %s"_fmt
            % columnsList(initList)
        }
    {}

    explicit
    Select(ColumnsNames const& colNames)
        : QueryPart {
            "SELECT %s"_fmt
            % columnsList(colNames)
        }
    {}

    NEXT_TOKEN(From, from)
};

struct Returning: public QueryPart {
    explicit
    Returning(std::string_view returnColumn)
        : QueryPart {
            "RETURNING %s"_fmt
            % returnColumn
        }
    {}
};

struct Values: public QueryPart {
    explicit
    Values(ColumnsNames const& colNames)
        : QueryPart {
            "(%s) VALUES(%s)"_fmt
            % columnsList(colNames)
            % placeholdersList(colNames.size())
        }
    {}

    NEXT_TOKEN(Returning, returning)
};

struct Insert: public QueryPart {
    explicit
    Insert(std::string_view tableName)
        : QueryPart {
            "INSERT INTO %s"_fmt
            % tableName
        }
    {}

    NEXT_TOKEN(Values, values)
};

struct Set: public QueryPart {
    explicit
    Set(std::initializer_list<std::string> initList)
        : QueryPart {
            "SET %s"_fmt
            % columnsSettersList(initList)
        }
    {}

    explicit
    Set(ColumnsNames const& colNames)
        : QueryPart {
            "SET %s"_fmt
            % columnsSettersList(colNames)
        }
    {}

    NEXT_TOKEN(Where, where)
};

struct Update: public QueryPart {
    explicit
    Update(std::string_view tableName)
        : QueryPart {
            "UPDATE %s"_fmt
            % tableName
        }
    {}

    NEXT_TOKEN(Set, set)
};

struct Delete: public QueryPart {
    explicit
    Delete(std::string_view tableName)
        : QueryPart {
            "DELETE FROM %s"_fmt
            % tableName
        }
    {}

    NEXT_TOKEN(Where, where)
};

class Query: public QueryPart {
    public:
        explicit
        Query(pqxx::work& txn)
            : QueryPart{txn}
        {}
    
        NEXT_TOKEN(Select, select)
        NEXT_TOKEN(Insert, insert)
        NEXT_TOKEN(Update, update)
        NEXT_TOKEN(Delete, delete_)
    };

class Transaction {
public:
    Transaction(pqxx::connection& conn, std::string_view transactionName)
        : txn_{conn, transactionName}
    {}

    explicit
    Transaction(pqxx::connection& conn)
        : txn_{conn}
    {}

    pqxx::work& work() {
        return txn_;
    }

    Query query() {
        return Query{txn_};
    }

private:
    pqxx::work txn_;
};



#undef NEXT_TOKEN

template <class C, class... Ts>
using EnableIfConstruct = std::enable_if_t<std::is_constructible_v<C, Ts...>>;

template <class E>
class Entity {
public:
    struct Metadata {
        std::string name{};
        std::string tableName{};

        std::string primeryKey = "id";
        std::string procDelCascade{};

        ColumnsNames insertedColumns{};
        ColumnsNames updatedColumns{};     
    };

public:
    template <
        class... Ts,
        typename=EnableIfConstruct<DataView, Ts...>
    >
    Entity(Ts&&... ts) 
        : data_{std::forward<Ts>(ts)...}
    {}

    int id() const {
        return data_.get<int>("id");
    }

    int insertMe(Transaction& txn) const {
        auto row = txn.work().exec_prepared1(
            queryName("insert"),
            data_.tryToParams(metadata().insertedColumns)
        );
        return row.front().template as<int>();
    }

    void updateMe(Transaction& txn, int id) const {
        auto params = data_.tryToParams(metadata().updatedColumns);
        params.append(id);

        txn.work().exec_prepared(
            queryName("update"),
            params
        );
    }

    void updateMe(Transaction& txn) const {
        updateMe(txn, id());
    }

    void deleteMe(Transaction& txn, int id) const {
        txn.work().exec_prepared(
            queryName("delete"),
            id
        );
    }

    void deleteMe(Transaction& txn) const {
        deleteMe(txn, id());
    }

    void deleteCascadeMe(Transaction& txn, int id) const {
        txn.work().exec_prepared(
            queryName("delete_cascade"),
            id
        );
    }

    void deleteCascadeMe(Transaction& txn) const {
        deleteCascadeMe(txn, id());
    }

    void patchMe(Transaction& txn, int id, ColumnsNames const& colNames) const {
        auto query = txn.query()
            .update(metadata().tableName)
            .set(colNames)
            .where("id = %s", id);

        query(data_.tryToParams(colNames));
    }

    void patchMe(Transaction& txn, ColumnsNames const& colNames) const {
        patchMe(txn, colNames, id());
    }

public:
    static
    E getById(Transaction& txn, int id) {
        auto row = txn.work().exec_prepared1(
            queryName("get_by_id"),
            id
        );
        return E{row};
    }

    static
    pqxx::result getAll(Transaction& txn) {
        return txn.work().exec_prepared(
            queryName("get_all")
        );
    }

    static
    From select(Transaction& txn, ColumnsNames const& colNames = {}) {
        return colNames.empty()
            ? txn.query().select().from(metadata().tableName)
            : txn.query().select(colNames).from(metadata().tableName);
    }

    static
    Insert insert(Transaction& txn, ColumnsNames const& colNames = {}) {
        return txn.query().insert(metadata().tableName);
    }

    static
    Update update(Transaction& txn) {
        txn.query().update(metadata().tableName);
    }

    static
    Delete delete_(Transaction& txn) {
        txn.query().delete_(metadata().tableName);
    }

    static
    void delete_(Transaction& txn, int id) {
        auto query = txn.query()
            .delete_(metadata().tableName)
            .where("id=%s", id);
        query();
    }

    static
    void deleteCascade(Transaction& txn, std::string_view where) {
        auto query = queryDeleteCascade(where);
        query.push_back(';');
        txn.work().exec(query);
    }

public:
    static
    void queriesPrepare(pqxx::connection& conn) {
        prepareGedById(conn);
        prepareGetAll(conn);
        prepareInsert(conn);
        prepareUpdate(conn);
        prepareDelete(conn);
        
        if (not metadata().procDelCascade.empty()) {
            prepareDelCascade(conn);
        }
    }

    static
    std::string queryName(std::string_view queryName) {
        return (
            "%s_%s"_fmt
            % metadata().name
            % queryName
        ).str();
    }

private:
    static
    Metadata& metadata() {
        return E::metadata_;
    }

    static
    std::string queryDeleteCascade(std::string_view where) {
        return (
            "DO $$ "
            "   DECLARE r RECORD; "
            "BEGIN "
            "   FOR r IN %s LOOP "
            "       CALL %s(r.id);"
            "   END LOOP;"
            "END "
            "$$"_fmt
            % Select{"id"}
                .from(metadata().tableName)
                .where(where)
                .popSemicolon()
            % metadata().procDelCascade
        ).str();
    }

    static
    std::string queryDeleteCascade() {
        return queryDeleteCascade("1=1");
    }

    static
    void prepareGedById(pqxx::connection& conn) {
        conn.prepare(
            queryName("get_by_id"),
            Select{}
                .from(metadata().tableName)
                .where("id=$1")
                .popSemicolon()
        );
    }

    static
    void prepareGetAll(pqxx::connection& conn) {
        conn.prepare(
            queryName("get_all"),
            Select{}
                .from(metadata().tableName)
                .popSemicolon()
        );
    }

    static
    void prepareInsert(pqxx::connection& conn) {
        conn.prepare(
            queryName("insert"),
            Insert{metadata().tableName}
                .values(metadata().insertedColumns)
                .returning("id")
                .popSemicolon()
        );
    }

    static
    void prepareUpdate(pqxx::connection& conn) {
        auto columns = metadata().updatedColumns;
        conn.prepare(
            queryName("update"),
            Update{metadata().tableName}
                .set(columns)
                .where("id = $%s", columns.size() + 1)
                .popSemicolon()
        );
    }

    static
    void prepareDelete(pqxx::connection& conn) {
        conn.prepare(
            queryName("delete"),
            Delete{metadata().tableName}
                .where("id=$1")
                .popSemicolon()
        );
    }

    static
    void prepareDelCascade(pqxx::connection& conn) {
        conn.prepare(
            queryName("delete_cascade"),
            queryDeleteCascade("id=$1")
        );
    }

protected:
    DataView data_{};
};


class User
    : public Entity<User>
{
    using Base = Entity<User>;

public:
    static Metadata metadata_;

public:
    template <
        class... Ts,
        typename=EnableIfConstruct<DataView, Ts...>
    >
    User(Ts&&... ts) 
        : Base{std::forward<Ts>(ts)...}
    {}

    nlohmann::json toJson() const {
        return data_.toJson();
    }
    
};

User::Metadata User::metadata_ {
    .name = "user",
    .tableName = "test",
    .insertedColumns = {"name", "surname", "age", "is_student", "login", "res"},
    .updatedColumns = {"name", "surname", "age", "is_student", "login", "res"}
};

int main() {
    auto j = json::parse(
        R"({"name": "M","surname": "R","age":1000,"is_student":true,"login":"lobstr4","res": "OOOO..00000"})"
    );

    DataView es{j};
    cout << es.isJson() << endl
        << es.jsonGet("age") << endl
        << es.get<int>("age") << endl
        << es.get<double>("uu", 98.7);

    pqxx::connection conn("host=localhost port=5432 dbname=test user=postgres password=root");
    User::queriesPrepare(conn);

    // pqxx::work tx{conn};
    Transaction txn{conn};


    auto res = txn.work().exec(
        "SELECT "
        "'misha'     AS name, "
        "'rakov'     AS surname, "
        "20          AS age, "
        "true        AS is_student, "
        "4.5         AS avg_score, "
        "NULL        AS null_value"
    );

    DataView e2{res.front()};
    cout << e2.isRow() << endl
        << e2.rowGet("age").c_str() << endl
        << e2.get<int>("age") << endl
        << e2.get<double>("uu", 98.7) << endl;

    cout << e2.toJson().dump(4);

    User::delete_(txn, 8);

    User user{es};
    for (auto row : User::getAll(txn)) {
        cout << User{row}.toJson().dump(4) << endl;
    }

    cout << User::getById(txn, 4).toJson().dump(8) << endl;

    // user.patchMe(txn, 8, {"res", "age"});
    // auto [names, params] = es.toNamesParams();

    // auto query = "INSERT INTO Test(%s) VALUES($1, $2, $3, $4, $5, $6) RETURNING id;"_fmt % columnsList(names);
    
    // auto p2 = es.toParams({"name", "surname"});
    // auto q2 = "UPDATE test SET name=$1, surname=$2 WHERE id = 6;"_fmt;

    // auto p3 = es.toParams({"one", "two"});
    // auto q3 = "INSERT INTO test2 (%s) VALUES($1, $2);"_fmt % columnsList({"one", "two"});

    // tx.exec_params(q3.str(), p3);
    
    // cout << tx.exec_params1(query.str(), params).begin().as<int>() << endl;
    // es.jsonToParams({"rakov"});
    // es.tryJsonToParams({"rakov"});
    txn.work().commit();

    
}