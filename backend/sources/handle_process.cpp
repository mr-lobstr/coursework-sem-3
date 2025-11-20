#include <string_view>
#include <pqxx/pqxx>
#include "../headers/handle_process.hpp"
#include "../headers/roles.hpp"
#include "../headers/request.hpp"
#include "../headers/http_errors.hpp"
#include "../headers/response.hpp"
#include "../headers/app.hpp"
#include "../headers/format_literal.hpp"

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
        , [&, name = string{roleName}] 
        (Request& req, Transaction& _) {
            auto user = req.context().user();
            return user.roleId() == Role::byName(name).id();
        }
    );
}


HandleProcess& HandleProcess::roleRight(Role const& role) {
    return right(
        role.name()
        , [&role] (Request& req, Transaction& _) {
            return req.context().user().role() == role;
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
    authorize(req, txn);    
    checkRights(req, txn);  
    return logic(req, txn);
}


void HandleProcess::authorize(Request& req, Transaction& txn) const {
    if (not authorize_) {
        return;
    }

    log("authorize...");
    authorize_(req, txn);
    log(
        "authorized user with id=%s"
      , req.context().user().id()
    );
}


namespace {

string rightsToStr(set<string> const& rights) {
    string res{};

    for (auto& right : rights) {
        res += right + ", ";
    }

    res.pop_back();
    res.pop_back();
    return res;
}

}


void HandleProcess::checkRights(Request& req, Transaction& txn) const {
    if (rights_.empty()) {
        return;
    }

    log("check user rights...");
    auto& userRights = req.context().userRights();

    for (auto& [right, check] : rights_) {
        if (check(req, txn)) {
            userRights.insert(right);
        }
    }
    if (userRights.empty()) {
        throw NotEnoughRights{};
    }

    log("user rights: %s", rightsToStr(userRights));
}


Response HandleProcess::logic(Request& req, Transaction& txn) const
try {
    log("logic start...");
    auto resp = logic_(req, req.context(), txn);
    resp.data(req);
    log("logic completed");

    return resp;
} catch (sql_error const& e) {
    if (catchSqlErr_) {
        catchSqlErr_(req, e.sqlstate());
    }
    throw Runtime{
        "unknown SQL error, code: '%s'; what: %s"
        , e.sqlstate()
        , e.what()
    };
}