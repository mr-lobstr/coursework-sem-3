#include "../headers/roles.hpp"
#include "../headers/macros.hpp"
// #include "roles.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

METADATA(Roles) {
    .entityName = "role",
    .tableName = "roles"
};

namespace {

PREPARE(
    [] (pqxx::connection& conn) {
        Roles{}.prepareCRUD(conn);
        Role::roles(&conn);

        Role::admin.load();
        Role::teacher.load();
        Role::student.load();
    }
)

}

Role Role::admin{"admin"sv};
Role Role::teacher{"teacher"sv};
Role Role::student{"student"sv};


Role::Role(string_view name)
    : id_(-1)
    , name_{name}
{}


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


void Role::load() {
    *this = byName(name_);
}


bool operator==(Role const& lhs, Role const& rhs) noexcept {
    return lhs.id() == rhs.id();
}


bool operator!=(Role const& lhs, Role const& rhs) noexcept {
    return not (lhs == rhs);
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