#include "../headers/routes_tools.hpp"
#include "../headers/user.hpp"

using namespace std;
using namespace pqxx;

namespace {

auto getUserDataFor(Role const& role) {
    return [&] (Request& req, Context& ctx, Transaction& txn) -> Response {
        auto userId = ctx.pathParam<int>("user_id");
        auto tableName = role.name() + "s_data";

        auto data = txn.select()
            .from(tableName)
            .where("user_id = $1")
            .exec1(userId);

        return {DataView{data}.toJson()};
    };
}


auto postUserDataFor(Role const& role) {
    return [&] (Request& req, Context& ctx, Transaction& txn) -> Response {
        auto userId = ctx.pathParam<int>("user_id");
        auto tableName = role.name() + "s_data";

        auto [colNames, params] = DataView{
            req.jBody()
        }.toNamesParams();

        colNames.push_back("user_id");
        params.append(userId);

        auto id = txn.insert(tableName)
            .values(colNames)
            .returning("id")
            .exec1(params)
            .at("id")
            .as<Id>();

        return {{{"id", id}}, 201};
    };
}


auto putUserDataFor(Role const& role) {
    return [&] (Request& req, Context& ctx, Transaction& txn) -> Response {
        auto userId = ctx.pathParam<int>("user_id");
        auto tableName = role.name() + "s_data";

        auto [colNames, params] = DataView{
            req.jBody()
        }.toNamesParams();

        colNames.push_back("user_id");
        params.append(userId);

        auto id = txn.update(tableName)
            .set(colNames)
            .where("user_id = %s"_fmt % userId)
            (params);

        return {200};
    };
}


auto deleteUserDataFor(Role const& role) {
    return [&] (Request& req, Context& ctx, Transaction& txn) -> Response {
        auto userId = ctx.pathParam<int>("user_id");
        auto tableName = role.name() + "s_data";

        txn.delete_(tableName)
            .where("user_id = $1")
            (userId);
        
        return {200};
    };
}


auto checkForeignKey = [] (Request& req, string_view errCode) {
    if (errCode == "23503") {
        throw NotFound {
            "user with id=%s",
            req.context().pathParam<int>("user_id")
        };
    }
};


auto postStudDataSqlErr = [] (Request& req, string_view errCode) {
    checkForeignKey(req, errCode);

    if (errCode == "23514") {
        throw BadRequest {
            "unvalid education_form"
        };
    }
};


ROUTE(GET, "/admins/:user_id/data")
    .authorize(checkAccessToken)
    .logic(getUserDataFor(Role::admin));


ROUTE(GET, "/teachers/:user_id/data")
    .authorize(checkAccessToken)
    .logic(getUserDataFor(Role::teacher));


ROUTE(GET, "/students/:user_id/data")
    .authorize(checkAccessToken)
    .logic(getUserDataFor(Role::student));


ROUTE(POST, "/admins/:user_id/data")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(postUserDataFor(Role::admin))
    .catchSqlErr(checkForeignKey);


ROUTE(POST, "/teachers/:user_id/data")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(postUserDataFor(Role::teacher))
    .catchSqlErr(checkForeignKey);


ROUTE(POST, "/students/:user_id/data")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(postUserDataFor(Role::student))
    .catchSqlErr(postStudDataSqlErr);


ROUTE(PUT, "/admins/:user_id/data")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(putUserDataFor(Role::admin))
    .catchSqlErr(checkForeignKey);


ROUTE(PUT, "/teachers/:user_id/data")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(putUserDataFor(Role::teacher))
    .catchSqlErr(checkForeignKey);


ROUTE(PUT, "/students/:user_id/data")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(putUserDataFor(Role::student))
    .catchSqlErr(postStudDataSqlErr); 


ROUTE(DELETE, "/admins/:user_id/data")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(deleteUserDataFor(Role::admin));


ROUTE(DELETE, "/teachers/:user_id/data")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(deleteUserDataFor(Role::teacher));


ROUTE(DELETE, "/students/:user_id/data")
    .authorize(checkAccessToken)
    .roleRight(Role::admin)
    .logic(deleteUserDataFor(Role::student));
}