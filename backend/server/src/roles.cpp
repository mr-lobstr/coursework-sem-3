#include "../headers/roles.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

METADATA(Roles) {
    .entityName = "role",
    .tableName = "roles"
};


PREPARE(
    [] (pqxx::connection& conn) {
        Roles{}.prepareCRUD(conn);
        Role::roles(&conn);

        Role::admin = Role::byName("admin");
        Role::teacher = Role::byName("teacher");
        Role::student = Role::byName("student");
    }
)


Role Role::admin = {};
Role Role::teacher = {};
Role Role::student = {};


Role::Role(Entity const& e)
    : id_{e.get<Id>("id")}
    , name_{e.get<string>("name")}
{}


Id Role::id() const noexcept {
    return id_;
}


string const& Role::name() const noexcept {
    return name_;
}


vector<Role> const& Role::roles(connection* conn) {
    static auto roles_ = [&] {
        work txn{*conn};
        return Roles{&txn}.getAll();
    }();
    return roles_;
}


Role const& Role::byId(Id id) {
    static auto idToRole = [id] {
        map<Id, Role const*> res{};

        for (auto& role : roles()) {
            res[role.id()] = &role;
        }
        return res;
    }();
    return *idToRole.at(id);
}


Role const& Role::byName(string_view name) {
    static auto idToName = [&] {
        map<string, Role const*> res{};

        for (auto& role : roles()) {
            res[role.name()] = &role;
        }
        return res;
    }();
    return *idToName.at(string{name});
}


void to_json(json& j, Role const& role) {
    j["id"] = role.id();
    j["name"] = role.name();
}