#include "../headers/faculty.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;

using json = nlohmann::json;

METADATA(Faculties) {
    .entityName = "faculty",
    .tableName = "faculties",
    .allColumns = {"name", "description"}
};


PREPARE(
    [] (connection& conn) {
        Faculties{}.prepareCRUD(conn);
    }
);


Faculty& Faculty::id(Id id) {
    set("id", id);
    return *this;
}


string Faculty::name() const {
    return get<string>("name"); 
}


Faculty& Faculty::name(string_view name) {
    set("name", name);
    return *this;
}