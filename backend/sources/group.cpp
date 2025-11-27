#include "../headers/group.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

METADATA(Groups) {
    .entityName = "group",
    .tableName = "groups",
    .cascadeDelProc = "group_delete_cascade",
    .allColumns = {
        "name"
      , "start_year"
    }
};

namespace {

PREPARE(
    [] (connection& conn) {
        Groups{}.prepareCRUD(conn);
    }
);

}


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