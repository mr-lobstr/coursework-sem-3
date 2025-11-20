#ifndef MY_ATTEMPT_HPP_GUARD
#define MY_ATTEMPT_HPP_GUARD

#include <string>
#include <string_view>
#include <functional>
#include <boost/format.hpp>
#include "entity_table.hpp"
#include "utils.hpp"

class Attempt: public Entity {
public:
    template <
        class... Ts,
        typename=EnableIfConstruct<Entity, Ts...>
    >
    Attempt(Ts&&... ts)
        : Entity{std::forward<Ts>(ts)...}
    {}

    using Entity::id;
    Attempt& id(Id);

    Id testId() const;
    Attempt& testId(Id);

    Id studentId() const;
    Attempt& studentId(Id);

    double percentageResult() const;
    Attempt& percentageResult(double);

    Timestamp start() const;
    Attempt& start(Timestamp);
    Attempt& start(std::string_view);

    Timestamp finish() const;
    Attempt& finish(Timestamp);
    Attempt& finish(std::string_view);

public:
    bool closed() const;
};

using Attempts = Table<Attempt>;

#endif
