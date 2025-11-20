#ifndef MY_QUESTION_HPP_GUARD
#define MY_QUESTION_HPP_GUARD

#include <string>
#include <string_view>
#include <functional>
#include <boost/format.hpp>
#include "answer.hpp"
#include "answer_result.hpp"
#include "question_types.hpp"
#include "utils.hpp"


class Question: public Entity {
public:
    template <
        class... Ts,
        typename=EnableIfConstruct<Entity, Ts...>
    >
    Question(Ts&&... ts) 
        : Entity{std::forward<Ts>(ts)...}
    {}

    using Entity::id;
    Question& id(Id);

    Id typeId() const;
    QuestionType const& type() const;
    Question& type(QuestionType const&);

    Id testId() const;
    Question& testId(Id);

    unsigned number() const;
    Question& number(unsigned);

    std::string text() const;
    Question& text(std::string_view);

    int maxPoints() const;
    Question& maxPoints(int);

    nlohmann::json specification() const;
    Question& specification(nlohmann::json const&);

    nlohmann::json rightAnswer() const;
    Question& rightAnswer(nlohmann::json const&);

    AnswerResult checkAnswer(Answer const&) const;
};

using Questions = Table<Question>;

#endif