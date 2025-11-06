#include <memory>
#include <regex>
#include "../headers/queries.hpp"
#include "../headers/runtime_error.hpp"
#include "../headers/format_literal.hpp"

using namespace std;


namespace {
    void validateColumnName(string const& colName) {
    static auto simpleName = R"([A-Za-z_]\w*)";
    static auto inBrackets = R"(\"([^"]|"")*\")";
    static regex r{("^(%s|%s)$"_fmt % simpleName % inBrackets).str()};

    if (not regex_match(colName, r)) {
        Runtime("unvalid column name: '%s'", colName);
    }
}

string columnsList(ColumnsNames const& colNames) {
    string res{};

    for (auto& colName : colNames) {
        validateColumnName(colName);
        res += colName + ",";
    }

    res.pop_back();
    return res;
}

string columnsList(initializer_list<string> const& initList) {
    string res{};

    for (auto& colName : initList) {
        validateColumnName(colName);
        res += colName + ",";
    }

    res.pop_back();
    return res;
}

string placeholdersList(size_t cnt) {
    string res{};
    for (size_t i = 0; i < cnt; ++i) {
        res += "$" + to_string(i+1) + ",";
    }
    res.pop_back();
    return res;
}

string columnsSettersList(ColumnsNames const& colNames) {
    string res{};
    for (size_t i = 0; i < colNames.size(); ++i) {
        res += colNames[i] + "=$" + to_string(i+1) + ",";
    }
    res.pop_back();
    return res;
}

string columnsAndOrderList(ColumnsAndOrders const& cols) {
    string res{};
    for (auto& [col, ord] : cols) {
        validateColumnName(col);
        res += col + " " + ord + ",";
    }
    res.pop_back();
    return res;
}
}


template <class T>
T&& QueryBase::to() & {
    return move(static_cast<T&>(*this));
}


Query&& Query::add() {
    return move(*this);
}


Select&& QueryBase::select() && {
    add("SELECT *");
    return to<Select>();
}


Select QueryBase::select() & {
    QueryBase tmp{*this};
    return move(tmp).select();
}


Select&& QueryBase::select(ColumnsNames const& colNames) && {
    if (colNames.empty()) {
        return move(*this).select();
    }
    add("SELECT %s"_fmt % columnsList(colNames));
    return to<Select>();
}


Select QueryBase::select(ColumnsNames const& colNames) & {
    QueryBase tmp{*this};
    return move(tmp).select(colNames);
}


Select&& QueryBase::select(initializer_list<string> colNames) && {
    add("SELECT %s"_fmt % columnsList(colNames));
    return to<Select>();
}


Select QueryBase::select(initializer_list<string> colNames) & {
    QueryBase tmp{*this};
    return move(tmp).select(colNames);
}


Set&& QueryBase::set(ColumnsNames const& colNames) && {
    add("SET %s"_fmt % columnsSettersList(colNames));
    return to<Set>();
}


Set QueryBase::set(ColumnsNames const& colNames) & {
    QueryBase tmp{*this};
    return move(tmp).set(colNames);
}


From&& QueryBase::from(string_view tableName) && {
    add("FROM %s"_fmt % tableName);
    return to<From>();
}


From QueryBase::from(string_view tableName) & {
    QueryBase tmp{*this};
    return move(tmp).from(tableName);
}


Insert&& QueryBase::insert(string_view tableName) && {
    add("INSERT INTO %s"_fmt % tableName);
    return to<Insert>();
}


Insert QueryBase::insert(string_view tableName) & {
    QueryBase tmp{*this};
    return move(tmp).insert(tableName);
}


Update&& QueryBase::update(string_view tableName) && {
    add("UPDATE %s"_fmt % tableName);
    return to<Update>();
}


Update QueryBase::update(string_view tableName) & {
    QueryBase tmp{*this};
    return move(tmp).update(tableName);
}


Delete&& QueryBase::delete_(string_view tableName) && {
    add("DELETE FROM %s"_fmt % tableName);
    return to<Delete>();
}


Delete QueryBase::delete_(string_view tableName) & {
    QueryBase tmp{*this};
    return move(tmp).delete_(tableName);
}


Returning&& QueryBase::returning(string_view colName) && {
    add("RETURNING %s"_fmt % colName);
    return to<Returning>();
}


Returning QueryBase::returning(string_view colName) & {
    QueryBase tmp{*this};
    return move(tmp).returning(colName);
}


Values&& QueryBase::values(ColumnsNames const& colNames) && {
    add(
        "(%s) VALUES(%s)"_fmt
        % columnsList(colNames)
        % placeholdersList(colNames.size())
    );
    return to<Values>();
}


Values QueryBase::values(ColumnsNames const& colNames) & {
    QueryBase tmp{*this};
    return move(tmp).values(colNames);
}


Where&& QueryBase::where(string_view where_) && {
    add("WHERE %s"_fmt % where_);
    return to<Where>();
}


Where QueryBase::where(string_view where_) & {
    QueryBase tmp{*this};
    return move(tmp).where(where_);
}


Where&& QueryBase::where(boost::format const& where_) && {
    return to<Where>().where(where_.str());
}


Where QueryBase::where(boost::format const& where_) & {
    QueryBase tmp{*this};
    return move(tmp).where(where_);
}


Order&& QueryBase::order(string_view colName, string_view ord) && {
    string colName_{colName};
    validateColumnName(colName_);
    add("ORDER BY %s %s"_fmt % colName % ord);
    return to<Order>();
}


Order QueryBase::order(string_view colName, string_view ord) & {
    QueryBase tmp{*this};
    return move(tmp).order(colName, ord);
}


Order&& QueryBase::order(ColumnsAndOrders const& cols) && {
    add("ORDER BY %s"_fmt % columnsAndOrderList(cols));
    return to<Order>();
}


Order QueryBase::order(ColumnsAndOrders const& cols) & {
    QueryBase tmp{*this};
    return move(tmp).order(cols);
}


Func&& QueryBase::func(string_view funcName, unsigned argsCnt) && {
    add(
        "SELECT %s(%s)"_fmt
        % funcName
        % placeholdersList(argsCnt)
    );
    return to<Func>();
}


Func QueryBase::func(string_view funcName, unsigned argsCnt) & {
    QueryBase tmp{*this};
    return move(tmp).func(funcName, argsCnt);
}


Func&& QueryBase::fromFunc(string_view funcName, unsigned argsCnt) && {
    add(
        "FROM %s(%s)"_fmt
        % funcName
        % placeholdersList(argsCnt)
    );
    return to<Func>();
}


Func QueryBase::fromFunc(string_view funcName, unsigned argsCnt) & {
    QueryBase tmp{*this};
    return move(tmp).func(funcName, argsCnt);
}