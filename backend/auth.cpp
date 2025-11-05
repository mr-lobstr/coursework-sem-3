#define JWT_DISABLE_PICOJSON
#include "jwt-cpp/traits/nlohmann-json/traits.h"
#include <jwt-cpp/jwt.h>

#include <string>
#include <pqxx/params>
#include <boost/beast/http/fields.hpp>
#include "authorization_methods.hpp"
#include "rights.hpp"
#include "server/headers/http_errors.hpp"
#include "server/headers/macros.hpp"
#include "server/headers/response.hpp"
#include "server/headers/user.hpp"

using namespace std;
using namespace chrono;
using namespace boost::beast::http;

using traits = jwt::traits::nlohmann_json;
using json = nlohmann::json;

const string secret = "super_secret_key";

namespace {
string accessToken(User const& user, string const& secret) {
    auto token = jwt::create<traits>()
        .set_type("access_token")
        .set_issuer("auth_server")
        .set_expires_at(system_clock::now() + minutes{15})
        .set_id(to_string(user.id()))
        .sign(jwt::algorithm::hs256{secret});

    return (
        "access_token=%s; HttpOnly; Path=/; SameSite=None; Secure"_fmt % token
    ).str();
}


string refreshToken(User const& user, string const& secret) {
    auto token = jwt::create<traits>()
        .set_type("refresh_token")
        .set_issuer("auth_server")
        .set_expires_at(system_clock::now() + hours{1})
        .set_id(to_string(user.id()))
        .sign(jwt::algorithm::hs256{secret});

    return (
        "refresh_token=%s; HttpOnly; Path=/; SameSite=None; Secure"_fmt % token
    ).str();
}
}


ROUTE(POST, "/login")
    .authorize(plainLoginPass)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto j = ctx.user().toJson();
            j.erase("password_hash");
            j.erase("salt");

            Response resp{j};
            resp.set(field::set_cookie, accessToken(ctx.user(), secret));
            resp.insert(field::set_cookie, refreshToken(ctx.user(), secret));

            return resp;
        }
    );


ROUTE(POST, "/refresh")
    .authorize(checkRefreshToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto j = ctx.user().toJson();
            j.erase("password_hash");
            j.erase("salt");
            
            Response resp{j};
            resp.set(field::set_cookie, accessToken(ctx.user(), secret));
            return resp;
        }
    );