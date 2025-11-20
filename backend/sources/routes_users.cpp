#include "../headers/routes_tools.hpp"
#include "../headers/user.hpp"

using namespace std;
using namespace pqxx;

namespace {

ColumnsNames publicUsersCols = {
    "id",
    "role_id",
    "surname",
    "name",
    "middle_name",
    "login",
    "password_status"
};


ROUTE(GET, "/roles")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            return {Roles{txn}.getAll()};
        }
    );


ROUTE(GET, "/users/:user_id")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto userId = ctx.pathParam<int>("user_id");
            auto user = Users{txn}.getById(userId);

            user.del("password_hash");
            user.del("salt");
            return {user};
        }
    );


ROUTE(GET, "/users")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            Query query = Users{txn}.select(publicUsersCols);
            params params{};
            string where{};

            auto like = ctx.urlParam("like", ""s);
            auto role = ctx.urlParam("role", ""s);

            if (like != "" or role != "") {
                if (like != "") {
                    where +=
                        "(surname LIKE '%' || $1 || '%'"
                        " OR name LIKE '%' || $1 || '%'"
                        " OR middle_name LIKE '%' || $1 || '%'"
                        " OR login LIKE '%' || $1 || '%')";
                    params.append(like);
                }
    
                if (role != "") {
                    if (like != "") {
                        where += " AND ";
                    }

                    where += " role_id = $+";
                    params.append(Role::byName(role).id());
                }
    
                query.add().where(where);
            }

            if (auto column = ctx.urlParam("sort", ""s); column != "") {
                auto order = ctx.urlParam("sort_order", "ASC"s);
                query.add().order(column, order);
            }

            return {
                User::toArray(query(params))
            };
        }
    );


ROUTE(POST, "/users")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            User user = req.jBody();
            user.passwordRehash();
            user.passwordStatus("set_admin");         
            
            auto id = Users{txn}.post(user);
            return {{{"id", id}}, 201};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            auto& user = req.context().user();

            if (errCode == "23505") {
                throw Conflict {
                    "user with this login already exist"
                };
            }

            if (errCode == "23503") {
                throw NotFound {
                    "role with this id not found"
                };
            }
        }
    );


ROUTE(PUT, "/users/:user_id")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto userId = ctx.pathParam<int>("user_id");
            Users{txn}.update(userId, req.jBody());

            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "user with this login already exist"
                };
            }

            if (errCode == "23503") {
                throw NotFound {
                    "role with this id not found"
                };
            }
        }
    );


ROUTE(DELETE, "/users/:user_id")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto userId = ctx.pathParam<int>("user_id");
            auto cascade = ctx.urlParam("cascase", "no"s);

            if (cascade == "yes") {
                Users{txn}.deleteCascade(userId);
            } else {
                Users{txn}.delete_(userId);
            }
            
            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            auto& user = req.context().user();

            if (errCode == "23505" and user.roleId() == Role::teacher.id()) {
                throw Conflict {
                    "fail delete, there are related to him courses and tests"
                };
            }
        }
    );


ROUTE(PATCH, "/password")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            User user = req.jBody();
            auto userId = ctx.user().id();

            user.passwordRehash();
            user.passwordStatus("set_user");
            user.del("password");
            Users{txn}.patch(userId, user);
            
            return {200};
        }
    );


ROUTE(DELETE, "/users/:user_id/password")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            User user{};
            auto userId = ctx.pathParam<int>("user_id");

            user.passwordStatus("reset");
            Users{txn}.patch(userId, user);
            
            return {200};
        }
    );

}