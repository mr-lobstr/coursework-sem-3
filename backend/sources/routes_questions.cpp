#include "../headers/routes_tools.hpp"
#include "../headers/question.hpp"
#include "../headers/test.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

namespace {

auto questionsForStudent(Transaction& txn, Id testId) {
    static ColumnsNames questionPublicCols {
        "type_id"
      , "test_id"
      , "number"
      , "text"
      , "max_points"
      , "specification"
    };

    auto res = Questions{txn}
        .select(questionPublicCols)
        .where("test_id = $1")
        (testId);
    
    return Question::toArray(res);
}

ROUTE(GET, "/questions_types")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            return Response{QuestionTypes{txn}.getAll()};
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/questions")
    .authorize(checkAccessToken)
    .roleRight(Role::student)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");
            auto select = Questions{txn}.select();

            if (not in("student", ctx.userRights())) {
                auto questions = Questions{txn}
                    .getWhere("test_id=%s"_fmt % testId);

                return {questions};
            }

            auto test = Tests{txn}.getById(testId);

            if (test.resultViewMode() == "only_points") {
                throw NotEnoughRights{
                    "user cann`t see responses from previous attempts "
                    "of this test"
                };
            }

            return {
                questionsForStudent(txn, testId)
            };
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/questions/:question_id")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("question_id");
            return {
                Questions{txn}.getById(id)
            };
        }
    );


ROUTE(POST, "/courses/:course_id/tests/:test_id/questions")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");
            
            Question question = req.jBody();
            question.testId(testId);
            
            auto id = Questions{txn}.post(question);
            return {{{"id", id}}, 201};
        }
    );


ROUTE(PUT, "/courses/:course_id/tests/:test_id/questions/:question_id")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("question_id");
            auto s = req.jBody().dump();
            Questions{txn}.update(id, req.jBody());

            return {200};
        }
    );    


ROUTE(DELETE, "/courses/:course_id/tests/:test_id/questions/:question_id")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("question_id");
            auto cascade = ctx.urlParam("cascade", "no"s);

            if (cascade == "yes") {
                Questions{txn}.deleteCascade(id);
            } else {
                Questions{txn}.delete_(id);
            }
            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23503") {
                throw Conflict {
                    "fail delete, there are related to him answers"
                };
            }
        }
    );


ROUTE(POST, "/courses/:course_id/tests/:test_id/questions/order")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");
            
            for (auto j : req.jBody()) {
                auto questionId = j.at("question_id").get<Id>();
                Questions{txn}.patch(questionId, {"number"}, j);
            }

            return {200};
        }
    );
}