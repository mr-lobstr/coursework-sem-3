#ifndef MY_USER_HPP_GUARD
#define MY_USER_HPP_GUARD

#include <string>
#include <string_view>
#include <functional>
#include <boost/format.hpp>
#include "roles.hpp"
#include "utils.hpp"


class User: public Entity {
public:
    template <
        class... Ts,
        typename=utils::EnableIfConstruct<Entity, Ts...>
    >
    User(Ts&&... ts) 
        : Entity{std::forward<Ts>(ts)...}
    {}

    nlohmann::json toJson() const override;

    using Entity::id;
    User& id(Id);

    Id roleId() const;
    Role const& role() const;
    User& role(Role const&);

    std::string surname() const;
    User& surname(std::string_view);

    std::string name() const;
    User& name(std::string_view);

    std::string middleName() const;
    User& middleName(std::string_view);

    std::string login() const;
    User& login(std::string_view);

    std::string password() const;
    User& password(std::string_view);

    std::string passwordHash() const;
    User& passwordRehash();

    std::string passwordStatus() const;
    User& passwordStatus(std::string_view);

    bool checkPassword(std::string_view) const;

    std::string salt() const;

private:
    std::string genSalt() const;
    std::string genPasswordHash(std::string_view) const;
};

using Users = Table<User>;

#endif