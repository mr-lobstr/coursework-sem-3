#include "../headers/specialization.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;

using json = nlohmann::json;

METADATA(Specializations) {
    .entityName = "specialization",
    .tableName = "specializations",
    .allColumns = {"name", "code", "description"}
};


PREPARE(
    [] (connection& conn) {
        Specializations{}.prepareCRUD(conn);
    }
);


Specialization& Specialization::id(Id id) {
    set("id", id);
    return *this;
}


string Specialization::name() const {
    return get<string>("name"); 
}


Specialization& Specialization::name(string_view name) {
    set("name", name);
    return *this;
}