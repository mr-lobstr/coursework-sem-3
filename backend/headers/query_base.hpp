#ifndef MY_QUERY_BASE_HPP_GUARD
#define MY_QUERY_BASE_HPP_GUARD

#include <vector>
#include <string>
#include <string_view>
#include <initializer_list>
#include <pqxx/pqxx>
#include <boost/format.hpp>
#include "fwd_declare.hpp"

using ColumnsNames = std::vector<std::string>;

struct ColumnAndOrder {
    std::string columnName{};
    std::string order{"ASC"};
};

using ColumnsAndOrders = std::vector<ColumnAndOrder>;

class QueryBase {
public:
    explicit QueryBase(pqxx::work* = nullptr);
    explicit QueryBase(pqxx::work&);

    operator std::string() const &&;
    operator std::string_view() const &;

    std::string_view popSemicolon() const &;
    std::string popSemicolon() const &&;

    template <class... Ts>
    pqxx::result operator()(Ts&&... ts) {
        return (*this)(pqxx::params{std::forward<Ts>(ts)...});
    }

    template <class... Ts>
    pqxx::result::reference exec1(Ts&&... ts) {
        return this->exec1(pqxx::params{std::forward<Ts>(ts)...});
    }

    pqxx::result operator()(pqxx::params);
    pqxx::result::reference exec1(pqxx::params);

protected:
    Select&& select() &&;
    Select select() &;

    Select&& select(ColumnsNames const&) &&;
    Select select(ColumnsNames const&) &;

    Select&& select(std::initializer_list<std::string>) &&;
    Select select(std::initializer_list<std::string>) &;

    Insert&& insert(std::string_view) &&;
    Insert insert(std::string_view) &;

    Update&& update(std::string_view) &&;
    Update update(std::string_view) &;

    Delete&& delete_(std::string_view) &&;
    Delete delete_(std::string_view) &;

    Returning&& returning(std::string_view) &&;
    Returning returning(std::string_view) &;

    Values&& values(ColumnsNames const&) &&;
    Values values(ColumnsNames const&) &;

    From&& from(std::string_view) &&;
    From from(std::string_view) &;

    Set&& set(ColumnsNames const&) &&;
    Set set(ColumnsNames const&) &;

    Where&& where(std::string_view) &&;
    Where where(std::string_view) &;

    Where&& where(boost::format const&) &&;
    Where where(boost::format const&) &;

    Order&& order(std::string_view, std::string_view ord = "ASC") &&;
    Order order(std::string_view, std::string_view ord = "ASC") &;
    
    Order&& order(ColumnsAndOrders const&) &&;
    Order order(ColumnsAndOrders const&) &;

    Func&& func(std::string_view, unsigned argsCnt = 0) &&;
    Func func(std::string_view, unsigned argsCnt = 0) &;

    Func&& fromFunc(std::string_view, unsigned argsCnt = 0) &&;
    Func fromFunc(std::string_view, unsigned argsCnt = 0) &;

protected:
    template <class T> T&& to() &;

private:
    template <class T>
    T&& as() && {
        return static_cast<T&&>(std::move(*this));
    }

    pqxx::work& work();
    void add(std::string_view);
    void add(boost::format const&);

private:
    mutable std::string query_{};
    pqxx::work* pWork{nullptr};
};

#endif