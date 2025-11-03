#ifndef MY_TRANSACTION_HPP_GUARD
#define MY_TRANSACTION_HPP_GUARD

#include <string_view>
#include <pqxx/pqxx>
#include "queries.hpp"
#include "user.hpp"
#include "faculty.hpp"
#include "group.hpp"
#include "subject.hpp"
#include "specialization.hpp"

class Transaction {
public:
    explicit
    Transaction(pqxx::connection&);
    Transaction(pqxx::connection&, std::string_view);
    ~Transaction();

    pqxx::work& work();

    template <class...Ts>
    Select select(Ts&&...ts) {
        return Query{txn_}.select(std::forward<Ts>(ts)...);
    }

    template <class...Ts>
    Insert insert(Ts&&...ts) {
        return Query{txn_}.insert(std::forward<Ts>(ts)...);
    }

    template <class...Ts>
    Update update(Ts&&...ts) {
        return Query{txn_}.update(std::forward<Ts>(ts)...);
    }

    template <class...Ts>
    Delete delete_(Ts&&...ts) {
        return Query{txn_}.delete_(std::forward<Ts>(ts)...);
    }

    Users users();
    Roles roles();
    Faculties faculties();
    Specializations specializations();
    Groups groups();
    Subjects subjects();

private:
    pqxx::work txn_;
};

#endif