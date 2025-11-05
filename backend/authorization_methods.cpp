#include <iostream> 
#define JWT_DISABLE_PICOJSON
#include "jwt-cpp/traits/nlohmann-json/traits.h"
#include <jwt-cpp/jwt.h>

#include "authorization_methods.hpp"
#include "server/headers/http_errors.hpp"

using namespace std;
using namespace utils;
using namespace boost::beast::http;

using token_error = jwt::error::token_verification_error;
using token_exception = jwt::error::token_verification_exception;
using traits = jwt::traits::nlohmann_json;

void plainLoginPass(Request& req, Transaction& txn)
try {
    auto login = req.header("X-User-Login");
    auto pass = req.header("X-User-Password");
    auto users = txn.users().getWhere("login='%s'", login);

    if (users.size() != 1) {
        throw Unauthorized{"invalid login"};
    }

    auto user = users.front();
    if (not user.checkPassword(pass)) {
        throw Unauthorized{"invalid password"};
    }

    req.context().user() = user;
} catch (BadRequest const& e) {
    throw Unauthorized{e.what()};
}


const string secret_ = "super_secret_key";


namespace {

auto getToken(Request& req, string_view token) {
    auto cookies = req.header(field::cookie);
    auto pos = cookies.find(token);

    if (pos == string_view::npos) {
        throw Unauthorized{"cookies don`t contain jwt-token"};
    }

    pos += size(token);
    auto end = cookies.find(';', pos);
    return string {
        cookies.substr(pos, end - pos)
    };
}



void checkToken(jwt::decoded_jwt<traits> const& decodedToken, string const& tokenType) {
    auto verifier = jwt::verify<traits>()
        .with_type(tokenType)
        .with_issuer("auth_server")
        .allow_algorithm(jwt::algorithm::hs256{secret_});

    auto iss = decodedToken.get_issuer();

    error_code ec;
    verifier.verify(decodedToken, ec);

    if (not ec) {
        return;
    }

    if (token_error{ec.value()} == token_error::token_expired) {
        throw Unauthorized{"%s expiried", tokenType};
    }
    cout << ec.message() << endl;
    throw Unauthorized{"%s decode exception", tokenType};
}

}


void checkAccessToken(Request& req, Transaction& txn)
try {
    auto token = getToken(req, "access_token=");
    auto decoded = jwt::decode<traits>(token);
    auto userId = fromStr<Id>(decoded.get_id());

    checkToken(decoded, "access_token");
    req.context().user() = txn.users().getById(userId);
} catch (BadRequest const& e) {
    throw Unauthorized{e.what()};
}


void checkRefreshToken(Request& req, Transaction& txn)
try {
    auto token = getToken(req, "refresh_token=");
    auto decoded = jwt::decode<traits>(token);
    auto userId = fromStr<Id>(decoded.get_id());

    checkToken(decoded, "refresh_token");
    req.context().user() = txn.users().getById(userId);
} catch (BadRequest const& e) {
    throw Unauthorized{e.what()};
}