#include <string>
#include <pqxx/field>
#include "../headers/data_as_row.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;


DataAsRow::DataAsRow(row row)
    : row_{row}
{
    for (size_t i = 0; i < row_.size(); ++i) {
        colNamesToIndex.emplace(row_[i].name(), i);
    }
}


bool DataAsRow::has(string_view field) const {
    return find(field) != -1;
}


bool DataAsRow::isNull(string_view field) const {
    return rawGet(field).is_null();
}


field DataAsRow::rawGet(string_view colName) const {
    if (auto ind = find(colName); ind != -1 ) {
        return row_[ind];
    }
    throw UnknownField{"Row", colName};
}


row const& DataAsRow::impl() const noexcept {
    return row_;
}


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


json toJson(field const& f) try {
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


json DataAsRow::toJson() const {
    json j{};

    for (auto const& field : row_) {
        j[field.name()] = ::toJson(field);
    }
    return j;
}


ColNamesAndParams DataAsRow::toNamesParams() const {
    ColumnsNames names{};
    params params{};

    for (auto const& field : row_) {
        names.emplace_back(field.name());
        paramsAppend(params, field);
    }
    return {names, params};
}


params DataAsRow::tryToParams(ColumnsNames const& names) const {
    params params{};

    for (auto const& name : names) {
        paramsAppend(params, rawGet(name));
    }
    return params;
}

params DataAsRow::toParams(ColumnsNames const& names) const {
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

size_t DataAsRow::find(string_view colName) const {
    if (auto it = colNamesToIndex.find(colName); it != colNamesToIndex.end()) {
        return it->second;
    }
    return -1;
}


template <>
json DataAsRow::get<json>(string_view field) const
try {
    return json::parse(rawGet(field).c_str());
} catch (pqxx::conversion_error const& e) {
    throw Runtime("source field '%s': %s", field, e.what());
}