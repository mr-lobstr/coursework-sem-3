#ifndef MY_SUBJECT_HPP_GUARD
#define MY_SUBJECT_HPP_GUARD

#include <string>
#include <string_view>
#include <boost/format.hpp>
#include "entity.hpp"
#include "entity_table.hpp"
#include "utils.hpp"


class Subject: public Entity {
public:
    template <
        class... Ts,
        typename=utils::EnableIfConstruct<Entity, Ts...>
    >
    Subject(Ts&&... ts) 
        : Entity{std::forward<Ts>(ts)...}
    {}

    using Entity::id;
    Subject& id(Id);

    std::string name() const;
    Subject& name(std::string_view);
};

using Subjects = Table<Subject>;

#endif