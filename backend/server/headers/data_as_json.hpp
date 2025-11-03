#ifndef DATA_AS_JSON_HPP_GUARD
#define DATA_AS_JSON_HPP_GUARD

#include <nlohmann/json.hpp>
#include "utils.hpp"
#include "data_view_common.hpp"

class DataAsJson {
public:
    DataAsJson() noexcept = default;

    template <
        class... Ts,
        typename=utils::EnableIfConstruct<nlohmann::json, Ts...>
    >
    DataAsJson(Ts&&... ts)
        : j(std::forward<Ts>(ts)...)
    {
        if (not j.is_object()) {
            throw Runtime{
                "JSON contains %s, not the object"
                , j.type_name()
            };
        }
    }

    template <class T>
    void set(std::string_view field, T&& t) {
        j[field] = nlohmann::json(std::forward<T>(t));
    }

    template <class T>
    T get(std::string_view field) const
    try {
        return rawGet(field).get<T>();
    } catch (nlohmann::json::type_error const& e) {
        throw Runtime("field '%s': %s", field, e.what());
    }

    template <class T>
    T get(std::string_view field, T default_) const
    try {
        return get<T>(field);
    } catch (UnknownField const&) {
        return default_;
    }

    nlohmann::json const& rawGet(std::string_view) const;
    nlohmann::json& impl() noexcept;
    nlohmann::json const& impl() const noexcept;

    ColNamesAndParams toNamesParams() const;
    pqxx::params tryToParams(ColumnsNames const&) const;
    pqxx::params toParams(ColumnsNames const&) const;

private:
    nlohmann::json j{};
};

#endif