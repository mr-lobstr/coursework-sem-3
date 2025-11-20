#include "../headers/answer.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;


METADATA(Answers) {
    .entityName = "answer",
    .tableName = "answers",
    .allColumns = {
        "question_id"
      , "attempt_id"
      , "answer"
    }
};

namespace {

PREPARE(
    [] (connection& conn) {
        Answers{}.prepareCRUD(conn);
    }
);

}


Answer& Answer::id(Id id) {
    set("id", id);
    return *this;
}


Answer& Answer::questionId(Id id) {
    set("question_id", id);
    return *this;
}

Id Answer::questionId() const {
    return get<Id>("question_id");
}


Answer& Answer::attemptId(Id id) {
    set("attempt_id", id);
    return *this;
}

Id Answer::attemptId() const {
    return get<Id>("attempt_id");
}


Answer& Answer::answer(json const& j) {
    set("answer", j);
    return *this;
}

json Answer::answer() const {
    return get<json>("answer");
}
