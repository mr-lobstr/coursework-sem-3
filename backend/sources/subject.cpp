#include "../headers/subject.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

METADATA(Subjects) {
    .entityName = "subject",
    .tableName = "subjects",
    .cascadeDelProc = "subject_delete_cascade",
    .allColumns = {"name", "description"}
};

namespace {

PREPARE(
    [] (connection& conn) {
        Subjects{}.prepareCRUD(conn);
    }
);

}


Subject& Subject::id(Id id) {
    set("id", id);
    return *this;
}


string Subject::name() const {
    return get<string>("name"); 
}


Subject& Subject::name(string_view name) {
    set("name", name);
    return *this;
}