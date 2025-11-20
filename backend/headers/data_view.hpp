#ifndef MY_DATA_VIEW_HPP_GUARD
#define MY_DATA_VIEW_HPP_GUARD

#include <variant>
#include <string_view>
#include "data_as_json.hpp"
#include "data_as_row.hpp"


#define INVOKE_(method)\
    if (isJson()) {\
        return me<DataAsJson>().method;\
    } else {\
        return me<DataAsRow>().method;\
    }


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
        typename=EnableIfConstruct<Data, Ts...>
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
        if (isJson()) {
            return me<DataAsJson>().j;
        }
        return me<DataAsRow>().toJson();
    }


    void convertToJson() {
        if (not isJson()) {
            data_ = toJson();
        }
    }


    bool has(std::string_view field) const {
        INVOKE_(has(field))
    }


    bool isNull(std::string_view field) const {
        INVOKE_(isNull(field))
    }


    template <class T>
    void set(std::string_view field, T&& t) {
        convertToJson();
        me<DataAsJson>().set(field, std::forward<T>(t));
    }


    void del(std::string_view field) {
        convertToJson();
        me<DataAsJson>().j.erase(field);
    }
    

    template <class T>
    T get(std::string_view field) const {
        INVOKE_(get<T>(field))
    }


    template <class T>
    T get(std::string_view field, T default_) const {
        INVOKE_(get<T>(field, default_))
    }


    ColNamesAndParams toNamesParams() const {
        INVOKE_(toNamesParams())
    }


    pqxx::params tryToParams(ColumnsNames const& colNames) const {
        INVOKE_(tryToParams(colNames))
    }


    pqxx::params toParams(ColumnsNames const& colNames) const {
        INVOKE_(toParams(colNames))
    }

public:
    static
    std::vector<DataView> toArray(pqxx::result const&);

    static
    std::vector<DataView> toArray(nlohmann::json const& j);

private:
    template <class T>
    T const& me() const {
        return std::get<T>(data_);
    }


    template <class T>
    T& me() {
        return const_cast<T&>(
            std::as_const(*this).me<T>()
        );
    }

private:
    Data data_{};
};

template <typename T>
std::enable_if_t<std::is_base_of_v<DataView, T>> to_json(nlohmann::json& j, T const& t) {
    j = t.toJson();
}

#undef INVOKE_
#endif