#ifndef DATA_AS_ROW_HPP_GUARD
#define DATA_AS_ROW_HPP_GUARD

#include <nlohmann/json.hpp>
#include <pqxx/row>
#include "utils.hpp"
#include "data_view_common.hpp"

class DataAsRow {
public:
    DataAsRow() noexcept = default;
    DataAsRow(pqxx::row row);

    bool has(std::string_view) const;
    bool isNull(std::string_view) const;

    template <class T>
    T get(std::string_view field) const
    try {
        return rawGet(field).as<T>();
    } catch (pqxx::conversion_error const& e) {
        throw Runtime("source field '%s': %s", field, e.what());
    }

    template <class T>
    T get(std::string_view field, T default_) const
    try {
        return get<T>(field);
    } catch (UnknownField const&) {
        return default_;
    }

    pqxx::field rawGet(std::string_view) const;
    pqxx::row const& impl() const noexcept;

    nlohmann::json toJson() const;

    ColNamesAndParams toNamesParams() const;
    pqxx::params tryToParams(ColumnsNames const&) const;
    pqxx::params toParams(ColumnsNames const&) const;

private:
    std::size_t find(std::string_view columnName) const;

private:
    pqxx::row row_{};
    std::map<std::string_view, std::size_t> colNamesToIndex{};
};


template <>
nlohmann::json DataAsRow::get<nlohmann::json>(std::string_view) const;

#endif