#include "authorization_methods.hpp"
#include "server/headers/macros.hpp"
#include "server/headers/response.hpp"
#include "server/headers/user.hpp"

ROUTE(GET, "/users/:user_id")
    .authorize(plainLoginPass)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto userId = ctx.pathParam<int>("user_id");
            auto user = txn.users().getById(userId);
            return {user};
        }
    );