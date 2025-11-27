#include "../headers/routes_tools.hpp"
#include "../headers/group.hpp"

using namespace std;
using namespace pqxx;

namespace {

    ROUTE(GET, "/groups/:group_id")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("group_id");
            auto f = Groups{txn}.getById(id);

            return {f};
        }
    );


ROUTE(GET, "/groups")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            Query query = Groups{txn}.get();
            params params{};

            if (auto like = ctx.urlParam("like", ""s); like != "") {
                query.add().where("name LIKE '%' || $1 || '%'");
                params.append(like);
            }

            if (auto column = ctx.urlParam("sort", ""s); column != "") {
                auto order = ctx.urlParam("sort_order", "ASC"s);
                query.add().order(column, order);
            }

            return {
                Group::toArray(query(params))
            };
        }
    );


ROUTE(POST, "/groups")
    .authorize(checkAccessToken)
    .roleRight("admin")
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = Groups{txn}.post(req.jBody());
            return {{{"id", id}}, 201};
        }
    ).catchSqlErr( 
        [] (Request& req, string_view errCode) {
            if (errCode == "23503") {
                throw BadRequest {
                    "bad foreign key"
                };
            }
            if (errCode == "23505") {
                throw Conflict {
                    "group with this name already exist"
                };
            }
        }
    );


ROUTE(PUT, "/groups/:group_id")
    .authorize(checkAccessToken)
    .roleRight("admin")
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("group_id");
            Groups{txn}.update(id, req.jBody());

            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "group with this name already exist"
                };
            }
        }
    );    


ROUTE(DELETE, "/groups/:group_id")
    .authorize(checkAccessToken)
    .roleRight("admin")
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("group_id");
            auto cascade = ctx.urlParam("cascade", "no"s);

            if (cascade == "yes") {
                Groups{txn}.deleteCascade(id);
            } else {
                Groups{txn}.delete_(id);
            }
            
            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "fail delete, there are related to him "
                    "students or tests"
                };
            }
        }
    );


ROUTE(GET, "/groups/:group_id/students")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("group_id");
            auto res = txn.selectFunc("get_students_by_group")(id);
            
            return {
                User::toArray(res)
            };
        }
    );

}