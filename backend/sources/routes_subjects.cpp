#include "../headers/routes_tools.hpp"
#include "../headers/subject.hpp"

using namespace std;
using namespace pqxx;

namespace {

ROUTE(GET, "/subjects/:subject_id")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("subject_id");
            auto f = Subjects{txn}.getById(id);

            return {f};
        }
    );


ROUTE(GET, "/subjects")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            Query query = Subjects{txn}.get();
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
                Subject::toArray(query(params))
            };
        }
    );


ROUTE(POST, "/subjects")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = Subjects{txn}.post(req.jBody());
            return {{{"id", id}}, 201};
        }
    ).catchSqlErr( 
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "subject with this name already exist"
                };
            }
        }
    );


ROUTE(PUT, "/subjects/:subject_id")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("subject_id");
            Subjects{txn}.update(id, req.jBody());

            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "subject with this name already exist"
                };
            }
        }
    );    


ROUTE(DELETE, "/subjects/:subject_id")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("subject_id");
            auto cascade = ctx.urlParam("cascade", "no"s);

            if (cascade == "yes") {
                Subjects{txn}.deleteCascade(id);
            } else {
                Subjects{txn}.delete_(id);
            }
            
            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "fail delete, there are related to him courses"
                };
            }
        }
    );

}