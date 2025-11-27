#include <random>
#include <openssl/sha.h>
#include "../headers/user.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;

using json = nlohmann::json;

METADATA(Users) {
    .entityName = "user",
    .tableName = "users",
    .cascadeDelProc = "user_delete_cascade",
    .allColumns = {
        "role_id"
      , "name"
      , "surname"
      , "middle_name"
      , "login"
      , "salt"
      , "password_hash"
      , "password_status"
    },
    .updatedColumns = {
        "role_id"
      , "name"
      , "surname"
      , "middle_name"
      , "login"
    }
};


namespace {

PREPARE(
    [] (connection& conn) {
        Users{}.prepareCRUD(conn);
    }
);

}


User& User::id(Id id) {
    set("id", id);
    return *this;
}


Id User::roleId() const {
    return get<Id>("role_id");
}


Role const& User::role() const {
    return Role::byId(roleId());
}


User& User::role(Role const& role) {
    set("role_id", role.id());
    return *this;
}


string User::surname() const {
    return get<string>("surname"); 
}


User& User::surname(string_view surname) {
    set("surname", surname);
    return *this;
}


string User::name() const {
    return get<string>("name"); 
}


User& User::name(string_view name) {
    set("name", name);
    return *this;
}


string User::middleName() const {
    return get<string>("middle_name"); 
}


User& User::middleName(string_view middleName) {
    set("middle_name", middleName);
    return *this;
}


string User::login() const {
    return get<string>("login"); 
}


User& User::login(string_view login) {
    set("login", login);
    return *this;
}


string User::password() const {
    return get<string>("password"); 
}


User& User::password(string_view pass) {
    set("password", pass);
    passwordStatus("set_user");
    passwordRehash();
    return *this;
}


string User::passwordHash() const {
    return get<string>("password_hash"); 
}


bool User::checkPassword(string_view pass) const {
    return passwordHash() == genPasswordHash(pass); 
}


string User::salt() const {
    return get<string>("salt"); 
}


string User::passwordStatus() const {
    return get<string>("password_status"); 
}


User& User::passwordStatus(string_view status) {
    set("password_status", status);
    return *this;
}


string User::genSalt() const {
    string salt;
    salt.reserve(32);

    mt19937 rng(random_device{}());
    uniform_int_distribution<int> dist(32, 126);

    for (size_t i = 0; i < salt.capacity(); ++i) {
        salt.push_back(char{dist(rng)});
    }

    return salt;
}


string User::genPasswordHash(string_view pass) const {
    unsigned char buff[SHA256_DIGEST_LENGTH];
    auto password = string{pass} + salt();

    SHA256(
        reinterpret_cast<unsigned char const*>(password.c_str())
      , password.size()
      , buff
    );

    string hash{};
    hash.reserve(SHA256_DIGEST_LENGTH);

    for (auto c : buff) {
        hash += ' ' + c % ('}' - ' ');
    }
    return hash;
}


User& User::passwordRehash() {
    set("salt", genSalt());
    set("password_hash", genPasswordHash(password()));
    return *this;
}