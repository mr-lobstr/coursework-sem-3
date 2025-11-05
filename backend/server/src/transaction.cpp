#include <exception>
#include "../headers/transaction.hpp"

using namespace std;
using namespace pqxx;

Transaction::Transaction(connection& conn, string_view transactionName)
    : txn_{conn, transactionName}
{}


Transaction::Transaction(connection& conn)
    : txn_{conn}
{}


Transaction::~Transaction() {
    if (uncaught_exceptions() == 0) try {
        txn_.commit();
    } catch (...) {}
}


work& Transaction::work() {
    return txn_;
}


Users Transaction::users() {
    return {&txn_};
}


Roles Transaction::roles() {
    return {&txn_};
}


Faculties Transaction::faculties() {
    return {&txn_};
}


Specializations Transaction::specializations() {
    return {&txn_};
}


Groups Transaction::groups() {
    return {&txn_};
}


Subjects Transaction::subjects() {
    return {&txn_};
}


Courses Transaction::courses() {
    return {&txn_};
}