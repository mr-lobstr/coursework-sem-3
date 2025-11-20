#ifndef MY_TEST_HPP_GUARD
#define MY_TEST_HPP_GUARD

#include <string>
#include <string_view>
#include <functional>
#include <boost/format.hpp>
#include "roles.hpp"
#include "utils.hpp"


class Test: public Entity {
public:
    template <
        class... Ts,
        typename=EnableIfConstruct<Entity, Ts...>
    >
    Test(Ts&&... ts) 
        : Entity{std::forward<Ts>(ts)...}
    {}

    using Entity::id;
    Test& id(Id);

    Id courseId() const;
    Test& courseId(Id);

    Id authorId() const;
    Test& authorId(Id);

    std::string name() const;
    Test& name(std::string_view);

    std::string description() const;
    Test& description(std::string_view);

    int maxPoints() const;
    Test& maxPoints(int);

    unsigned attemptsLimit() const;
    Test& attemptsLimit(unsigned);

    std::string resultingAttempt() const;
    Test& resultingAttempt(std::string_view);

    std::string resultViewMode() const;
    Test& resultViewMode(std::string_view);

    unsigned durationLimit() const;
    Test& durationLimit(unsigned);

    Timestamp availableFrom() const;
    Test& availableFrom(Timestamp);
    Test& availableFrom(std::string_view);

    Timestamp availableUntil() const;
    Test& availableUntil(Timestamp);
    Test& availableUntil(std::string_view);

public:
    void checkDuration(Attempt const&, Timestamp const&) const;
    void solve(Transaction&, Attempt&, std::vector<Answer>&) const;
};

using Tests = Table<Test>;

#endif