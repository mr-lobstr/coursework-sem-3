#include <string_view>
#include <pqxx/pqxx>
#include "../headers/handle_process.hpp"
#include "../headers/roles.hpp"
#include "../headers/request.hpp"
#include "../headers/http_errors.hpp"
#include "../headers/response.hpp"

using namespace std;
using namespace pqxx;

HandleProcess& HandleProcess::authorize(Authorize f) {
    authorize_ = move(f);
    return *this;
}


HandleProcess& HandleProcess::right(string_view rightName, RightChecker f) {
    rights_[string{rightName}] = move(f);
    return *this;
}


HandleProcess& HandleProcess::roleRight(string_view roleName) {
    return right(
        roleName
        , [&, this] (Request& req, Transaction& _) {
            auto user = req.context().user();
            return user.roleId() == Role::byName(roleName).id();
        }
    );
}


HandleProcess& HandleProcess::logic(Logic f) {
    logic_ = move(f);
    return *this;
}


HandleProcess& HandleProcess::catchSqlErr(SqlErrorHandler f) {
    catchSqlErr_ = move(f);
    return *this;
}


Response HandleProcess::operator()(Request& req, Transaction& txn) const {
    try {
        authorize_(req, txn);
    } catch (exception const& e) {
        // cout << "during authorize: " << e.what() << endl;
    }
    try {
        checkRights(req, txn);
    } catch (exception const& e) {
        // cout << "during checkRights: " << e.what() << endl;
    }
    try {
        return logic(req, txn);
    } catch (exception const& e) {
        // cout << "during logic: " << e.what() << endl;
    }
}


void HandleProcess::checkRights(Request& req, Transaction& txn) const {
    if (rights_.empty()) {
        return;
    }

    auto& userRights = req.context().userRights();

    for (auto& [right, check] : rights_) {
        if (check(req, txn)) {
            userRights.insert(right);
        }
    }
    if (userRights.empty()) {
        throw NotEnoughRights{"pu-pu"};
    }
}


Response HandleProcess::logic(Request& req, Transaction& txn) const {
    try {
        auto resp = logic_(req, req.context(), txn);
        resp.data(req);
        return resp;
    } catch (sql_error const& e) {
        catchSqlErr_(req, e.sqlstate());
        throw Runtime{
            "unknown SQL error code: '%s'"
            , e.sqlstate()
        };
    }
}