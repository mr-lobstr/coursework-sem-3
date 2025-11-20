#ifndef MY_ANSWER_RESULT_HPP_GUARD
#define MY_ANSWER_RESULT_HPP_GUARD

#include <string>
#include <string_view>
#include <functional>
#include <boost/format.hpp>
#include "entity_table.hpp"
#include "utils.hpp"

class AnswerResult: public Entity {
public:
    template <
        class... Ts,
        typename=EnableIfConstruct<Entity, Ts...>
    >
    AnswerResult(Ts&&... ts)
        : Entity{std::forward<Ts>(ts)...}
    {}

    using Entity::id;
    AnswerResult& id(Id);

    Id answerId() const;
    AnswerResult& answerId(Id);

    int points() const;
    AnswerResult& points(int);

    double percentage() const;
    AnswerResult& percentage(double);

    nlohmann::json details() const;
    AnswerResult& details(nlohmann::json const&);
};

using AnswersResults = Table<AnswerResult>;

#endif
