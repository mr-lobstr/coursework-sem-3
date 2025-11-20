#include "../headers/routes_tools.hpp"
#include "../headers/test.hpp"

using namespace std;
using namespace pqxx;

namespace {

ROUTE(GET, "/tests/:test_id")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("test_id");
            return {
                Tests{txn}.getById(id)
            };
        }
    );
        


ROUTE(GET, "/courses/:course_id/tests")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<Id>("course_id");

            Query query = Tests{txn}.get();
            params params{};

            string s = ("course_id = %s "_fmt % id).str();

            if (auto like = ctx.urlParam("like", ""s); like != "") {
                s += "AND (name LIKE '%' || $+ || '%')";
                params.append(like);
            }
            query.add().where(s);

            if (auto column = ctx.urlParam("sort", ""s); column != "") {
                auto order = ctx.urlParam("sort_order", "ASC"s);
                query.add().order(column, order);
            }

            return {
                Test::toArray(query(params))
            };
        }
    );


ROUTE(POST, "/courses/:course_id/tests")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto authorId = ctx.user().id();
            auto courseId = ctx.pathParam<Id>("course_id");
            
            Test test = req.jBody();
            test.courseId(courseId);
            test.authorId(authorId);
            
            auto id = Tests{txn}.post(test);
            return {{{"id", id}}, 201};
        }
    ).catchSqlErr( 
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "test with this name already exist"
                };
            }
            if (errCode == "23514") {
                throw BadRequest {
                    "unvalid resulting_attempt"
                };
            }
            if (errCode == "P1001") {
                throw BadRequest {
                    "available_until before available_from"
                };
            }
        }
    );


ROUTE(PUT, "/courses/:course_id/tests/:test_id")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("test_id");
            Tests{txn}.update(id, req.jBody());

            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "test with this name already exist"
                };
            }
            if (errCode == "23514") {
                throw BadRequest {
                    "unvalid resulting_attempt"
                };
            }
            if (errCode == "P1001") {
                throw BadRequest {
                    "available_until before available_from"
                };
            }
        }
    );    


ROUTE(DELETE, "/courses/:course_id/tests/:test_id")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("test_id");
            auto cascade = ctx.urlParam("cascase", "no"s);

            if (cascade == "yes") {
                Tests{txn}.deleteCascade(id);
            } else {
                Tests{txn}.delete_(id);
            }
            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "fail delete, there are related to him attempts"
                };
            }
        }
    );

}