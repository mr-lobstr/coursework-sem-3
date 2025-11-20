#include "../headers/answer_result.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;


METADATA(AnswersResults) {
    .entityName = "answer_result",
    .tableName = "answers_results",
    .allColumns = {
        "answer_id"
      , "points"
      , "percentage"
      , "details"
    }
};

namespace {

PREPARE(
    [] (connection& conn) {
        AnswersResults{}.prepareCRUD(conn);
    }
);

}


AnswerResult& AnswerResult::id(Id id) {
    set("id", id);
    return *this;
}


AnswerResult& AnswerResult::answerId(Id id) {
    set("answer_id", id);
    return *this;
}

Id AnswerResult::answerId() const {
    return get<Id>("answer_id");
}


AnswerResult& AnswerResult::points(int pts) {
    set("points", pts);
    return *this;
}

int AnswerResult::points() const {
    return get<int>("points");
}


AnswerResult& AnswerResult::percentage(double p) {
    set("percentage", p);
    return *this;
}

double AnswerResult::percentage() const {
    return get<double>("percentage");
}


AnswerResult& AnswerResult::details(json const& j) {
    set("details", j);
    return *this;
}

json AnswerResult::details() const {
    return get<json>("details");
}
