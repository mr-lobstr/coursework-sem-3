#ifndef MY_ANSWER_HPP_GUARD
#define MY_ANSWER_HPP_GUARD

#include <string>
#include <string_view>
#include <functional>
#include <boost/format.hpp>
#include "entity_table.hpp"
#include "utils.hpp"

class Answer: public Entity {
public:
    template <
        class... Ts,
        typename=EnableIfConstruct<Entity, Ts...>
    >
    Answer(Ts&&... ts)
        : Entity{std::forward<Ts>(ts)...}
    {}

    using Entity::id;
    Answer& id(Id);

    Id questionId() const;
    Answer& questionId(Id);

    Id attemptId() const;
    Answer& attemptId(Id);

    nlohmann::json answer() const;
    Answer& answer(nlohmann::json const&);
};

using Answers = Table<Answer>;

#endif
