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


class Row
    : public pqxx::row
{
public:
    Row(pqxx::row row_)
        : row{row_}
    {
        for (size_t i = 0; i < size(); ++i) {
            nameMap_.emplace((*this)[i].name(), i);
        }
    }

    std::size_t find(std::string_view columnName) const {
        if (auto it = nameMap_.find(columnName); it != nameMap_.end()) {
            return it->second;
        }
        return -1;
    }

    pqxx::row::reference get(std::size_t ind) const {
        if (ind >= size() or ind == -1) {
            throw std::out_of_range{"index"};
        }
        return (*this)[ind];
    }

    pqxx::row::reference get(std::string_view columnName) const {
        if (auto ind = find(columnName); ind != -1 ) {
            return get(ind);
        }
        throw Runtime(R"(unknown column name: "%s")", columnName);
    }

private:
    std::map<std::string_view, std::size_t> nameMap_{};
};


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


void to_json(nlohmann::json& j, pqxx::field const& f) {
    j = toJson(f);
}


class EntitySource {
    using Source = std::variant<
        nlohmann::json,
        Row
    >;

    enum SourceTypes {
        JSON,
        ROW
    };

    template <SourceTypes> struct Me;

public:
    template <
        class... Ts,
        typename=std::enable_if_t<std::is_constructible_v<Source, Ts...>>
    >
    EntitySource(Ts&&... ts) 
        : source_{std::forward<Ts>(ts)...}
    {
        if (isJson()) {
            if (not me<json>().is_object()) {
                throw Runtime(R"(JSON contains %s, not the object)", me<json>().type_name());
            }
        }
    }

    bool isJson() const noexcept {
        return source_.index() == JSON;
    }

    bool isRow() const noexcept {
        return source_.index() == ROW;
    }

    nlohmann::json toJson() const {
        json j{};

        for (auto const& field : me<Row>()) {
            j[field.name()] = ::toJson(field);
        }
        return j;
    }

    void convertToJson() {
        if (not isJson()) {
            source_ = toJson();
        }
    }

    nlohmann::json const& jsonGet(std::string_view field) const {
        assertJson();

        if (auto it = me<json>().find(field); it != me<json>().end()) {
            return *it;
        }
        throw Runtime(R"(unknown field name: "%s")", field);
    }

    pqxx::row::reference rowGet(std::string_view field) const {
        assertRow();
        return me<Row>().get(field);
    }

private:
    void assertJson() const {
        if (not isJson()) {
            throw Runtime("source type isn`t json");
        }
    }

    void assertRow() const {
        if (not isRow()) {
            throw Runtime("source type isn`t Row");
        }
    }

public:
    template <class T>
    T get(std::string_view field) const try {
        if (isJson()) {
            return jsonGet<T>(field);
        } else {
            return rowGet<T>(field);
        }
    } catch(exception const& e) {
        throw Runtime("in EntitySource::get: %s", e.what());
    }

    template <class T>
    T get(std::string_view field, T default_) const try {
        if (isJson()) {
            return jsonGet<T>(field, default_);
        } else {
            return rowGet<T>(field, default_);
        }
    } catch(exception const& e) {
        throw Runtime("in EntitySource::get(field, default): %s", e.what());
    }

private:
    template <class SType>
    SType& me() {
        return std::get<SType>(source_);
    }

    template <class SType>
    SType const& me() const {
        return std::get<SType>(source_);
    }

    template <class T>
    T jsonGet(std::string_view field) const try {
        return jsonGet(field).get<T>();
    } catch (nlohmann::json::type_error const&) {
        throw Runtime(R"(type error, field: "%s")", field);
    }

    template <class T>
    T rowGet(std::string_view field) const try {
        return rowGet(field).as<T>();
    } catch (pqxx::conversion_error const&) {
        throw Runtime(R"(type error, field: "%s")", field);
    }

    template <class T>
    T jsonGet(std::string_view field, T default_) const try {
        return jsonGet<T>(field);
    } catch (std::runtime_error const&) {
        return default_;
    }

    template <class T>
    T rowGet(std::string_view field, T default_) const try {
        return rowGet<T>(field);
    } catch (std::runtime_error const&) {
       return default_;
    }

private:
    Source source_{};
};


int main() {
    auto j = json::parse(
        R"({"name": "misha","surname": "rakov","age":20,"is_student":true,"avg_score":4.5,"null": null})"
    );

    EntitySource es{j};
    cout << es.isJson() << endl
        << es.jsonGet("age") << endl
        << es.get<int>("age") << endl
        << es.get<double>("uu", 98.7);

    pqxx::connection conn{"host=localhost port=5432 dbname=test user=postgres password=root"};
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

}