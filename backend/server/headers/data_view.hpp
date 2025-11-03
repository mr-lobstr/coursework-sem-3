#ifndef MY_DATA_VIEW_HPP_GUARD
#define MY_DATA_VIEW_HPP_GUARD

#include <variant>
#include <string_view>
#include "data_as_json.hpp"
#include "data_as_row.hpp"
#include "utils.hpp"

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
        typename=utils::EnableIfConstruct<Data, Ts...>
    >
    DataView(Ts&&... ts) 
        : data_{std::forward<Ts>(ts)...}
    {}

    bool isJson() const noexcept;
    bool isRow() const noexcept;

    nlohmann::json toJson() const;
    void convertToJson();

    nlohmann::json const& jsonGet(std::string_view) const;
    pqxx::row::reference rowGet(std::string_view) const;

    template <class T>
    void set(std::string_view field, T&& t) {
        convertToJson();
        me<DataAsJson>().set(field, std::forward<T>(t));
    }

    void del(std::string_view);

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

    ColNamesAndParams toNamesParams() const;
    pqxx::params tryToParams(ColumnsNames const&) const;
    pqxx::params toParams(ColumnsNames const&) const;

private:
    template <class SType>
    SType& me()
    try {
        return std::get<SType>(data_);
    } catch(std::bad_variant_access const&) {
        throw Runtime{
            "data type isn`t %s",
            isJson() ? "JSON" : "Row"
        };
    }

    template <class SType>
    SType const& me() const
    try {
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

#endif