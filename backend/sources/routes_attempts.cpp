#include <chrono>
#include <memory>
#include <boost/asio/steady_timer.hpp>
#include "../headers/routes_tools.hpp"
#include "../headers/attempt.hpp"
#include "../headers/question.hpp"
#include "../headers/test.hpp"

using namespace std;
using namespace pqxx;
using namespace chrono;
using boost::asio::steady_timer;

namespace {

void createAttemptClosedTimer(Id attemptId, unsigned durationLimit) {
    auto timer = make_shared<steady_timer>(
        App::app().ioContext()
      , seconds{60 * (1 + durationLimit)}
    );

    timer->async_wait([timer, attemptId] (auto ec) {
        if (ec) {
            return;
        }

        auto txn = App::app().newTransaction();
        auto attempt = Attempts{txn}.getById(attemptId);

        if (attempt.closed()) {
            return;
        }

        attempt.percentageResult(0)
            .finish(system_clock::now());

        Attempts{txn}.patch(
            {"percentage_result", "finish"}
            , attempt
        );

    });
}


auto questionsForStudent(Transaction& txn, Id testId) {
    static ColumnsNames questionPublicCols {
        "id" 
      , "type_id"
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
    
    return Questions::toEntities(res);
}


ROUTE(POST, "/courses/:course_id/tests/:test_id/attempts")
    .authorize(checkAccessToken)
    .roleRight(Role::student)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<Id>("test_id");
            auto userId = ctx.user().id();
            auto test = Tests{txn}.getById(testId);

            auto attempt = Attempt{}
                .studentId(userId)
                .testId(testId)
                .start(system_clock::now());
            
            auto id = Attempts{txn}.post(attempt);
            createAttemptClosedTimer(id, test.durationLimit());

            return {
                {
                    {"id", id},
                    {"questions", questionsForStudent(txn, testId)}
                }
                , 201
            };
        }
    )
    .catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "P1003") {
                throw Conflict {
                    "maximum number of attempts has been exceeded"
                };
            }
            if (errCode == "P1004") {
                throw NotEnoughRights {
                    "student's group is not allowed to take this test"
                };
            }
            if (errCode == "P1006") {
                throw Conflict {
                    "previous attempt is not finished yet"
                };
            }
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/students/:student_id/attempts")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .roleRight(Role::student)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto testId = ctx.pathParam<int>("test_id");
            auto studentId = ctx.pathParam<int>("student_id");

            auto res = Attempts{txn}
                .get()
                .where("student_id = $1 AND test_id = $2")
                (studentId, testId);

            return {
                Attempts::toEntities(res)
            };
        }
    );


ROUTE(GET, "/courses/:course_id/tests/:test_id/attempts/:attempt_id")
    .authorize(checkAccessToken)
    .right("course_teacher", courseTeacher)
    .roleRight(Role::student)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto attemptId = ctx.pathParam<int>("attempt_id");
            auto attempt = Attempts{txn}.getById(attemptId);
            auto rights = ctx.userRights();
            auto userId = ctx.user().id();

            if (in("student", rights) and attempt.studentId() != userId) {
                throw NotEnoughRights{"student did not make this attempt"};
            }

            if (not attempt.closed()) {
                return {202};
            }

            return {attempt};
        }
    );


ROUTE(GET, "/tests/:test_id/students/:student_id/attempts_count")
    .authorize(checkAccessToken)
    .roleRight(Role::student)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto studentId = ctx.user().id();
            auto testId = ctx.pathParam<int>("test_id");

            auto res = txn
                .selectFunc("get_student_attempt_stats")
                (testId,  studentId);

            return {
                DataView::toArray(res)
            };
        }
    );

}