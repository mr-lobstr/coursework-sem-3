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
#include "course.hpp"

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
    Courses courses();

    auto func(std::string_view funcName) {
        return
        [this, fName = std::string{funcName}]
        (auto&&... args) {
            return Query{txn_}
                .func(fName, sizeof...(args))(
                    std::forward<decltype(args)>(args)...
                );
        };
    }

    auto selectFunc(std::string_view funcName, ColumnsNames const& colNames = {}) {
        return
        [&, this, fName = std::string{funcName}]
        (auto&&... args) {
            return select(colNames)
                .fromFunc(fName, sizeof...(args))(
                    std::forward<decltype(args)>(args)...
                );
        };
    }

private:
    pqxx::work txn_;
};

#endif