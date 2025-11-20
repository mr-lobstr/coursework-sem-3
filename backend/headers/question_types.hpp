#ifndef MY_QUESTION_TYPES_HPP_GUARD
#define MY_QUESTION_TYPES_HPP_GUARD

#include <string>
#include <string_view>
#include <vector>
#include <pqxx/pqxx>
#include "entity.hpp"
#include "entity_table.hpp"

class QuestionType {
public:
    QuestionType() = default;
    QuestionType(Entity const&);
    QuestionType(std::string_view);

    Id id() const noexcept;
    std::string const& name() const noexcept;

    void load();

    friend
    bool operator==(Role const&, Role const&) noexcept;

    friend
    bool operator!=(Role const&, Role const&) noexcept;

    static
    std::vector<QuestionType> const& types(pqxx::connection* = nullptr);
    static
    QuestionType const& byId(Id);
    static
    QuestionType const& byName(std::string_view);

public:
    static QuestionType WithChoiceAnswers;

private:
    Id id_{};
    std::string name_{};
};

using QuestionTypes = Table<QuestionType>;

void to_json(nlohmann::json&, QuestionType const&);

#endif