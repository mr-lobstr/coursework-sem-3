#include <memory>
#include "../headers/query_base.hpp"
#include "../headers/runtime_error.hpp"
#include "../headers/utils.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/app.hpp"

using namespace std;
using namespace pqxx;
using namespace utils;

QueryBase::QueryBase(pqxx::work* work)
    : pWork{work}
{}


QueryBase::QueryBase(pqxx::work& work)
    : pWork{&work}
{}


void setPlaceholders(string& q) {
    int placeNum = 0;
    auto it = find(q.begin(), q.end(), '$');
    
    while (it != q.end()) {
        ++it;

        if (isdigit(*it)) {
            auto beg = it;
            while (isdigit(*++it))
                ;
            placeNum = fromStr<int>({beg, it});
        } else if (*it == '=' or *it == '+') {
            placeNum += (*it == '+');
            *it = ' ';
            auto strNum = to_string(placeNum);
            q.insert(it, strNum.begin(), strNum.end());
        }

        it = find(it, q.end(), '$');
    }
}


QueryBase::operator string() const && {
    setPlaceholders(query_);
    return query_;
}


QueryBase::operator string_view() const & {
    setPlaceholders(query_);
    return query_;
}


string_view QueryBase::popSemicolon() const & {
    string_view query{*this};
    query.remove_suffix(1);
    return query;
}


string QueryBase::popSemicolon() const && {
    string query{*this};
    query.pop_back();
    return query;
}


result QueryBase::operator()(params params) {
    setPlaceholders(query_);
    App::log()("execution query '%s'"_fmt % query_);
    auto res =  work().exec_params(query_, params);
    App::log()("%s lines recivied"_fmt % res.size());
    return res;
}


result::reference QueryBase::exec1(params params) {
    App::log()("execution query '%s'"_fmt % query_);
    auto res =  work().exec_params1(query_, params);
    App::log()("one line recivied");
    return res;
}


work& QueryBase::work() {
    if (pWork) {
        return *pWork;
    }
    Runtime("for query '%s', transaction object is not specified", query_);
}


void QueryBase::add(string_view next) {
    query_.reserve(query_.size() + next.size() + 1);
    
    if (not query_.empty()) {
        query_.back() = ' ';
    }
    query_ += next;
    query_.push_back(';');
}


void QueryBase::add(boost::format const& next) {
    add(next.str());
}


template <class T>
T&& QueryBase::to() & {
    return move(static_cast<T&>(*this));
}