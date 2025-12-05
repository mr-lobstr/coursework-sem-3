#include <chrono>
#include <memory>
#include <boost/asio/steady_timer.hpp>
#include "../headers/routes_tools.hpp"
#include "../headers/answer.hpp"
#include "../headers/attempt.hpp"
#include "../headers/question.hpp"
#include "../headers/test.hpp"

using namespace std;
using namespace pqxx;
using namespace chrono;
using boost::asio::steady_timer;

namespace {

ROUTE(POST, "/courses/:course_id/tests/:test_id/answers")
    .authorize(checkAccessToken)
    .roleRight("student")
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto studentId = ctx.user().id();
            auto testId = ctx.pathParam<Id>("test_id");

            auto answers = Answers::toEntities(req.jBody());
            auto test = Tests{txn}.getById(testId);

            auto attempts = Attempts{txn}
                .select()
                .where("test_id = $1 AND student_id = $2 AND finish is NULL")
                (testId, studentId);

            if (attempts.empty()) {
                throw NotFound{"no attempts started"};
            }

            Attempt attempt = attempts.front();
            if (attempt.studentId() != studentId) {
                throw NotEnoughRights{"student did not make this attempt"};
            }

            test.solve(txn, attempt, answers);
            return {200};
        }
    );
}