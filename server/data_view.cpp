#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <pqxx/pqxx>
#include <nlohmann/json.hpp>
#include "./my_runtime_exception.hpp"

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
        : Runtime{R"(unknown source (%s) field: "%s")", sourceType, fieldName}
    {}
};

class JsonSource {
    using Json = nlohmann::json;

public:
    JsonSource() noexcept = default;

    template <
        class... Ts,
        typename=std::enable_if_t<std::is_constructible_v<Json, Ts...>>
    >
    JsonSource(Ts&&... ts)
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

class RowSource {
public:
    RowSource() noexcept = default;

    RowSource(pqxx::row row)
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

class EntitySource {
    using Source = std::variant<
        JsonSource,
        RowSource
    >;

    enum SourceTypes {
        JSON,
        ROW
    };

public:
    template <
        class... Ts,
        typename=std::enable_if_t<std::is_constructible_v<Source, Ts...>>
    >
    EntitySource(Ts&&... ts) 
        : source_{std::forward<Ts>(ts)...}
    {}

    bool isJson() const noexcept {
        return source_.index() == JSON;
    }

    bool isRow() const noexcept {
        return source_.index() == ROW;
    }

    nlohmann::json toJson() const {
        return me<RowSource>().toJson();
    }

    void convertToJson() {
        if (not isJson()) {
            source_ = toJson();
        }
    }

    nlohmann::json const& jsonGet(std::string_view field) const {
        return me<JsonSource>().rawGet(field);
    }

    pqxx::row::reference rowGet(std::string_view field) const {
        return me<RowSource>().rawGet(field);
    }

    template <class T>
    T get(std::string_view field) const {
        if (isJson()) {
            return me<JsonSource>().get<T>(field);
        } else {
            return me<RowSource>().get<T>(field);
        }
    }

    template <class T>
    T get(std::string_view field, T default_) const {
        if (isJson()) {
            return me<JsonSource>().get<T>(field, default_);
        } else {
            return me<RowSource>().get<T>(field, default_);
        }
    }

    using ColNamesAndParams = std::pair<ColumnsNames, pqxx::params>;

    ColNamesAndParams toNamesParams() const {
        if (isJson()) {
            return me<JsonSource>().toNamesParams();
        } else {
            return me<RowSource>().toNamesParams();
        }
    }

    pqxx::params tryToParams(ColumnsNames const& names) const {
        if (isJson()) {
            return me<JsonSource>().tryToParams(names);
        } else {
            return me<RowSource>().tryToParams(names);
        }
    }

    pqxx::params toParams(ColumnsNames const& names) const {
        if (isJson()) {
            return me<JsonSource>().toParams(names);
        } else {
            return me<RowSource>().toParams(names);
        }
    }

private:
    template <class SType>
    SType& me() try {
        return std::get<SType>(source_);
    } catch(std::bad_variant_access const&) {
        throw Runtime{
            "source type isn`t %s",
            isJson() ? "JSON" : "Row"
        };
    }

    template <class SType>
    SType const& me() const try {
        return std::get<SType>(source_);
    } catch(std::bad_variant_access const&) {
        throw Runtime{
            "source type isn`t %s",
            isJson() ? "JSON" : "Row"
        };
    }

private:
    Source source_{};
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

using Transaction = pqxx::work;

class Entity {
public:
    struct Metadata {
        std::string name{};
        std::string tableName{};

        std::string primeryKey = "id";
        std::string procedureNameDelCascade{};

        ColumnsNames insertedColumns{};
        ColumnsNames updatedColumns{};     
    };

public:
    Entity() noexcept = default;

    template <
        class... Ts,
        typename=std::enable_if_t<std::is_constructible_v<EntitySource, Ts...>>
    >
    Entity(Ts&&... ts) 
        : source_{std::forward<Ts>(ts)...}
    {}

protected:
    static
    std::string querySelect(Metadata const& md) {
        return (
            "SELECT * FROM %s"_fmt
            % md.tableName
        ).str();
    }

    static
    std::string querySelect(Metadata const& md, std::string_view where) {
        return (
            "%s WHERE %s"_fmt
            % querySelect(md)
            % where
        ).str();
    }

    static
    std::string querySelect(Metadata const& md, ColumnsNames const& colNames) {
        return (
            "SELECT %s FROM %s"_fmt
            % columnsList(colNames)
            % md.tableName
        ).str();
    }

    static
    std::string querySelect(Metadata const& md, ColumnsNames const& colNames, std::string_view where) {
        return (
            "%s WHERE %s"_fmt
            % querySelect(md, colNames)
            % where
        ).str();
    }

    static
    std::string queryInsert(Metadata const& md, ColumnsNames const& colNames) {
        return (
            "INSERT INTO %s(%s) VALUES(%s) RETURNING %s"_fmt
            % md.tableName
            % columnsList(colNames)
            % placeholdersList(colNames.size())
            % md.primeryKey
        ).str();
    }

    static
    std::string queryInsert(Metadata const& md) {
        return queryInsert(md, md.insertedColumns);
    }

    static
    std::string queryUpdate(Metadata const& md, ColumnsNames const& colNames) {
        return (
            "UPDATE %s SET %s"_fmt
            % md.tableName
            % columnsSettersList(colNames)
        ).str();
    }

    static
    std::string queryUpdate(Metadata const& md) {
        return queryUpdate(md, md.updatedColumns);
    }

    static
    std::string queryUpdate(Metadata const& md, ColumnsNames const& colNames, std::string_view where) {
        return (
            "%s WHERE %s"_fmt
            % queryUpdate(md, colNames)
            % where
        ).str();
    }

    static
    std::string queryUpdate(Metadata const& md, std::string_view where) {
        return queryUpdate(md, md.updatedColumns, where);
    }

    static
    std::string queryDelete(Metadata const& md) {
        return (
            "DELETE FROM %s"_fmt
            % md.tableName
        ).str();
    }

    static
    std::string queryDelete(Metadata const& md, std::string_view where) {
        return (
            "%s WHERE %s"_fmt
            % queryDelete(md)
            % where
        ).str();
    }

    static
    std::string queryDeleteCascade(Metadata const& md, std::string_view where) {
        return (
            "DO $$ "
            "   DECLARE r RECORD; "
            "BEGIN "
            "   FOR R IN %s LOOP "
            "       CALL %s;"
            "   END LOOP;"
            "END "
            "$$;"_fmt
            % querySelect(md, {"id"}, where)
            % md.procedureNameDelCascade
        ).str();
    }

    static
    std::string queryName(Metadata const& md, std::string_view queryName) {
        return ("%s_%s"_fmt % md.name % queryName).str();
    }

    static
    void prepareGedById(pqxx::connection& conn, Metadata const& md) {
        conn.prepare(queryName(md, "get_by_id"), querySelect(md, "id = $1"));
    }

    static
    void prepareGetAll(pqxx::connection& conn, Metadata const& md) {
        conn.prepare(queryName(md, "get_all"), querySelect(md));
    }

    static
    void prepareInsert(pqxx::connection& conn, Metadata const& md) {
        conn.prepare(queryName(md, "insert"), queryInsert(md));
    }

    static
    void prepareUpdate(pqxx::connection& conn, Metadata const& md) {
        conn.prepare(queryName(md, "update"), queryUpdate(md, "id = $1"));
    }

    static
    void prepareDelete(pqxx::connection& conn, Metadata const& md) {
        conn.prepare(queryName(md, "delete"), queryDelete(md, "id = $1"));
    }

    static
    void prepareDeleteCascade(pqxx::connection& conn, Metadata const& md) {
        conn.prepare(queryName(md, "delete_cascade"), queryDeleteCascade(md, "id = $1"));
    }

    static
    void registerQueries(pqxx::connection& conn, Metadata const& md) {
        prepareGedById(conn, md);
        prepareGetAll(conn, md);
        prepareInsert(conn, md);
        prepareUpdate(conn, md);
        prepareDelete(conn, md);
        
        if (not md.procedureNameDelCascade.empty()) {
            prepareDeleteCascade(conn, md);
        }
    }

public:
    

protected:
    EntitySource source_{};
};

int main() {
    auto j = json::parse(
        R"({"name": "M","surname": "R","age":20,"is_student":true,"login":"lobstr3","res": "Ahiiweviv"})"
    );

    EntitySource es{j};
    cout << es.isJson() << endl
        << es.jsonGet("age") << endl
        << es.get<int>("age") << endl
        << es.get<double>("uu", 98.7);

    pqxx::connection conn("host=localhost port=5432 dbname=test user=postgres password=root");
    pqxx::work tx{conn};

    auto res = tx.exec(
        "SELECT "
        "'misha'     AS name, "
        "'rakov'     AS surname, "
        "20          AS age, "
        "true        AS is_student, "
        "4.5         AS avg_score, "
        "NULL        AS null_value"
    );

    EntitySource e2{res.front()};
    cout << e2.isRow() << endl
        << e2.rowGet("age").c_str() << endl
        << e2.get<int>("age") << endl
        << e2.get<double>("uu", 98.7) << endl;

    cout << e2.toJson().dump(4);
    auto [names, params] = es.toNamesParams();

    auto query = "INSERT INTO Test(%s) VALUES($1, $2, $3, $4, $5, $6) RETURNING id;"_fmt % columnsList(names);
    
    auto p2 = es.toParams({"name", "surname"});
    auto q2 = "UPDATE test SET name=$1, surname=$2 WHERE id = 6;"_fmt;

    auto p3 = es.toParams({"one", "two"});
    auto q3 = "INSERT INTO test2 (%s) VALUES($1, $2);"_fmt % columnsList({"one", "two"});

    tx.exec_params(q3.str(), p3);
    
    // cout << tx.exec_params1(query.str(), params).begin().as<int>() << endl;
    // es.jsonToParams({"rakov"});
    // es.tryJsonToParams({"rakov"});
    tx.commit();

    
}