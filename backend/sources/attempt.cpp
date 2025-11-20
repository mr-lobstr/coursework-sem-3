#include "../headers/attempt.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;


METADATA(Attempts) {
    .entityName = "attempt",
    .tableName = "attempts",
    .allColumns = {
        "test_id"
      , "student_id"
      , "start"
    }
};


namespace {

PREPARE(
    [] (connection& conn) {
        Attempts{}.prepareCRUD(conn);
    }
);

}


Attempt& Attempt::id(Id id) {
    set("id", id);
    return *this;
}


Attempt& Attempt::testId(Id id) {
    set("test_id", id);
    return *this;
}

Id Attempt::testId() const {
    return get<Id>("test_id");
}


Attempt& Attempt::studentId(Id id) {
    set("student_id", id);
    return *this;
}


Id Attempt::studentId() const {
    return get<Id>("student_id");
}


Attempt& Attempt::percentageResult(double p) {
    set("percentage_result", p);
    return *this;
}


double Attempt::percentageResult() const {
    return get<double>("percentage_result");
}


Attempt& Attempt::start(std::string_view s) {
    set("start", s);
    return *this;
}


Attempt& Attempt::start(Timestamp ts) {
    return start(strTime(ts));
}


Timestamp Attempt::start() const {
    return parseTimestamp(get<string>("start"));
}


Attempt& Attempt::finish(std::string_view s) {
    set("finish", s);
    return *this;
}


Attempt& Attempt::finish(Timestamp ts) {
    return finish(strTime(ts));
}


Timestamp Attempt::finish() const {
    return parseTimestamp(get<string>("finish"));
}


bool Attempt::closed() const {
    return isNull("finish");
}
