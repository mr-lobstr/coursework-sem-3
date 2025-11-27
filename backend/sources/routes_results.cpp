#include "../headers/routes_tools.hpp"
#include "../headers/answer_result.hpp"
#include "../headers/test.hpp"
#include "../headers/attempt.hpp"

using namespace std;
using namespace pqxx;

namespace {

ROUTE(GET, "/courses/:course_id/tests/:test_id/attempts/:attempt_id/answer_results")
    .authorize(checkAccessToken)
    .roleRight("student")
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto studentId = ctx.user().id();
            auto attemptId = ctx.pathParam<Id>("attempt_id");
            auto testId = ctx.pathParam<Id>("test_id");

            if (in("student", ctx.userRights())) {
                auto attempt = Attempts{txn}.getById(attemptId);

                if (attempt.studentId() != studentId) {
                    throw NotEnoughRights {
                        "student did not make this attempt"
                    };
                }

                auto test = Tests{txn}.getById(testId);

                if (test.resultViewMode() != "with_details") {
                    throw NotEnoughRights {
                        "student can't see his answers results"
                    };
                }
            }

            auto answerResults = txn
                .selectFunc("get_answers_results_by_attempt")
                (attemptId);

            return {
                AnswerResult::toArray(answerResults)
            };
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/students/:student_id/results")
    .authorize(checkAccessToken)
    .roleRight("student")
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");
            auto studentId = ctx.pathParam<Id>("student_id");

            auto res = txn
                .selectFunc("get_result_by_student")
                (testId, studentId);

            return {DataView{res.front()}};
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/groups/:group_id/results")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");
            auto groupId = ctx.pathParam<Id>("group_id");

            auto res = txn
                .selectFunc("get_results_by_group")
                (testId, groupId);

            return {
                DataView::toArray(res)
            };
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/groups/:group_id/avg_results")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");
            auto groupId = ctx.pathParam<Id>("group_id");

            auto res = txn
                .selectFunc("get_test_average_by_group")
                (testId, groupId);

            return {
                DataView{res.front()}
            };
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/avg_results")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");

            auto res = txn
                .selectFunc("get_test_average")
                (testId);

            return {
                DataView{res.front()}
            };
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/avg_time")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");

            auto res = txn
                .selectFunc("get_test_average_time")
                (testId);

            return {
                DataView{res.front()}
            };
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/groups/:group_id/avg_time")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");
            auto groupId = ctx.pathParam<Id>("group_id");

            auto res = txn
                .selectFunc("get_test_average_time_by_group")
                (testId, groupId);

            return {
                DataView{res.front()}
            };
        }
    );
}