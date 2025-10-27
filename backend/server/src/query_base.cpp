#include <memory>
#include "../headers/query_base.hpp"
#include "../headers/runtime_error.hpp"
#include "../headers/format_literal.hpp"

using namespace std;
using namespace pqxx;

QueryBase::QueryBase(pqxx::work* work)
    : pWork{work}
{}


QueryBase::QueryBase(pqxx::work& work)
    : pWork{&work}
{}


QueryBase::operator string() const && {
    return query_;
}


QueryBase::operator string_view() const & {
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
    return work().exec_params(query_, params);
}


result::reference QueryBase::exec1(params params) {
    return work().exec_params1(query_, params);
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