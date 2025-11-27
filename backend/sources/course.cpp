#include "../headers/course.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

METADATA(Courses) {
    .entityName = "course",
    .tableName = "courses",
    .cascadeDelProc = "course_delete_cascade",
    .allColumns = {
        "name"
      , "subject_id"
      , "author_id"
      , "semester_number"
      , "description"
    },
    .updatedColumns = {
        "name"
      , "semester_number"
      , "description"
    }   
};

namespace {

PREPARE(
    [] (connection& conn) {
        Courses{}.prepareCRUD(conn);
    }
);

}


Id Course::authorId() const {
    return get<Id>("author_id");
}


Course& Course::authorId(Id id) {
    set("author_id", id);
    return *this;
}