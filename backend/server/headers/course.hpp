#ifndef MY_COURSE_HPP_GUARD
#define MY_COURSE_HPP_GUARD

#include <string>
#include <string_view>
#include <functional>
#include <boost/format.hpp>
#include "entity.hpp"
#include "entity_table.hpp"
#include "utils.hpp"


class Course: public Entity {
public:
    template <
        class... Ts,
        typename=utils::EnableIfConstruct<Entity, Ts...>
    >
    Course(Ts&&... ts) 
        : Entity{std::forward<Ts>(ts)...}
    {}

    using Entity::id;
    Course& id(Id);

    Id authorId() const;
    Course& authorId(Id);
};

using Courses = Table<Course>;

#endif