#include <chrono>
#include "../headers/test.hpp"
#include "../headers/attempt.hpp"
#include "../headers/answer.hpp"
#include "../headers/question.hpp"
#include "../headers/answer_result.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

METADATA(Tests) {
    .entityName = "test",
    .tableName = "tests",
    .cascadeDelProc = "test_delete_cascade",
    .allColumns = {
        "course_id"
      , "author_id"
      , "name"
      , "description"
      , "attempts_limit"
      , "resulting_attempt"
      , "result_view_mode"
      , "duration_limit"
      , "available_from"
      , "available_until"
    }
};

namespace {

PREPARE(
    [] (connection& conn) {
        Tests{}.prepareCRUD(conn);
    }
);

}


Test& Test::id(Id id) {
    set("id", id);
    return *this;
}


Test& Test::courseId(Id id) {
    set("course_id", id);
    return *this;
}


Id Test::courseId() const {
    return get<Id>("course_id");
}


Test& Test::authorId(Id id) {
    set("author_id", id);
    return *this;
}


Id Test::authorId() const {
    return get<Id>("author_id");
}


Test& Test::name(string_view name) {
    set("name", name);
    return *this;
}

string Test::name() const {
    return get<string>("name");
}


Test& Test::description(string_view desc) {
    set("description", desc);
    return *this;
}


string Test::description() const {
    return get<string>("description");
}


Test& Test::maxPoints(int points) {
    set("max_points", points);
    return *this;
}


int Test::maxPoints() const {
    return get<int>("max_points");
}


Test& Test::attemptsLimit(unsigned limit) {
    set("attempts_limit", limit);
    return *this;
}


unsigned Test::attemptsLimit() const {
    return get<unsigned>("attempts_limit");
}


Test& Test::resultingAttempt(string_view resulting) {
    set("resulting_attempt", resulting);
    return *this;
}


string Test::resultingAttempt() const {
    return get<string>("resulting_attempt");
}


Test& Test::resultViewMode(string_view resulting) {
    set("result_view_mode", resulting);
    return *this;
}


string Test::resultViewMode() const {
    return get<string>("result_view_mode");
}


Test& Test::durationLimit(unsigned duration) {
    set("duration_limit", duration);
    return *this;
}

unsigned Test::durationLimit() const {
    return get<unsigned>("duration_limit");
}


Test& Test::availableFrom(string_view from) {
    set("available_from", from);
    return *this;
}


Test& Test::availableFrom(Timestamp ts) {
    return availableFrom(strTime(ts));
}


Timestamp Test::availableFrom() const {
    return parseTimestamp(get<string>("available_from"));
}


Test& Test::availableUntil(string_view until) {
    set("available_until", until);
    return *this;
}


Test& Test::availableUntil(Timestamp ts) {
    return availableUntil(strTime(ts));
}


Timestamp Test::availableUntil() const {
    return parseTimestamp(get<string>("available_until"));
}

using namespace chrono;

void Test::checkDuration(Attempt const& attempt, Timestamp const& now) const {
    auto testSolvingTime = duration_cast<minutes>(
        now - attempt.start()
    ).count();

    if (testSolvingTime > durationLimit() + 1) {
        throw Conflict("allowed time for solving the test has been exceeded");
    }
}


void Test::solve(Transaction& txn, Attempt& attempt, vector<Answer>& answers) const {
    auto now = system_clock::now();
    checkDuration(attempt, now);
    
    int points{};
    int maxPoints{};

    for (auto& answer : answers) {           
        answer.attemptId(attempt.id());
        auto id = Answers{txn}.post(answer);
        answer.id(id);
        
        auto question = Questions{txn}.getById(
            answer.questionId()
        );
        maxPoints += question.maxPoints();

        auto result = question.checkAnswer(answer);
        points += result.points();
        AnswersResults{txn}.post(result);
    }

    attempt.percentageResult(100.0 * points / maxPoints);
    attempt.finish(now);

    Attempts{txn}.patch(
        {"percentage_result", "finish"}
        , attempt
    );
}