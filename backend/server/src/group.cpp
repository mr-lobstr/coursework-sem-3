#include "../headers/group.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;

using json = nlohmann::json;

METADATA(Groups) {
    .entityName = "group",
    .tableName = "groups",
    .allColumns = {
        "name"
      , "faculty_id"
      , "specialization_id"
      , "education_level"
      , "start_year"
    }
};


PREPARE(
    [] (connection& conn) {
        Groups{}.prepareCRUD(conn);
    }
);


Group& Group::id(Id id) {
    set("id", id);
    return *this;
}


string Group::name() const {
    return get<string>("name"); 
}


Group& Group::name(string_view name) {
    set("name", name);
    return *this;
}