#include "rights.hpp"
#include "server/headers/user.hpp"
#include "server/headers/request_context.hpp"

bool IMySelf(Request& req, Transaction& txn) {
    auto& ctx = req.context();
    return ctx.user().id() == ctx.pathParam<Id>("user_id");
} 