#ifndef MY_SPECIALIZATION_HPP_GUARD
#define MY_SPECIALIZATION_HPP_GUARD

#include <string>
#include <string_view>
#include <boost/format.hpp>
#include "entity.hpp"
#include "entity_table.hpp"
#include "utils.hpp"


class Specialization: public Entity {
public:
    template <
        class... Ts,
        typename=utils::EnableIfConstruct<Entity, Ts...>
    >
    Specialization(Ts&&... ts) 
        : Entity{std::forward<Ts>(ts)...}
    {}

    using Entity::id;
    Specialization& id(Id);

    std::string name() const;
    Specialization& name(std::string_view);
};

using Specializations = Table<Specialization>;

#endif