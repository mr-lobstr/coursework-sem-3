#include "authorization_methods.hpp"
#include "server/headers/http_errors.hpp"

using namespace std;

void plainLoginPass(Request& req, Transaction& txn)
try {
    auto login = req.header("X-User-Login");
    auto pass = req.header("X-User-Password");
    auto users = txn.users().getWhere("login='%s'", login);

    if (users.size() != 1) {
        throw Unauthorized("invalid login");
    }

    auto user = users.front();
    if (not user.checkPassword(pass)) {
        throw Unauthorized("invalid password");
    }

    req.context().user() = user;
} catch (BadRequest const& e) {
    throw Unauthorized(e.what());
}