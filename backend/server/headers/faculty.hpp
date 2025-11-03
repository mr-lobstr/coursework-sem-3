#ifndef MY_FACULTY_HPP_GUARD
#define MY_FACULTY_HPP_GUARD

#include <string>
#include <string_view>
#include <boost/format.hpp>
#include "entity.hpp"
#include "entity_table.hpp"
#include "utils.hpp"


class Faculty: public Entity {
public:
    template <
        class... Ts,
        typename=utils::EnableIfConstruct<Entity, Ts...>
    >
    Faculty(Ts&&... ts) 
        : Entity{std::forward<Ts>(ts)...}
    {}

    using Entity::id;
    Faculty& id(Id);

    std::string name() const;
    Faculty& name(std::string_view);
};

using Faculties = Table<Faculty>;

#endif