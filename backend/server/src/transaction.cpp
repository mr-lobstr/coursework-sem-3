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
    return Users{&txn_};
}


Roles Transaction::roles() {
    return Roles{&txn_};
}