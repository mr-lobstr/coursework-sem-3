#ifndef MY_ROLE_HPP_GUARD
#define MY_ROLE_HPP_GUARD

#include <string>
#include <string_view>
#include <vector>
#include <pqxx/pqxx>
#include "entity.hpp"
#include "entity_table.hpp"

class Role {
public:
    Role() = default;
    Role(Entity const&);
    Role(std::string_view);

    Id id() const noexcept;
    std::string const& name() const noexcept;
    void load();

public:
    friend
    bool operator==(Role const&, Role const&) noexcept;

    friend
    bool operator!=(Role const&, Role const&) noexcept;

    static
    std::vector<Role> const& roles(pqxx::connection* = nullptr);
    static
    Role const& byId(Id);
    static
    Role const& byName(std::string_view);

public:
    static Role admin;
    static Role teacher;
    static Role student;

private:
    Id id_{};
    std::string name_{};
};

using Roles = Table<Role>;

void to_json(nlohmann::json&, Role const&);

#endif