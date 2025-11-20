#include "../headers/question_types.hpp"
#include "../headers/macros.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

METADATA(QuestionTypes) {
    .entityName = "type",
    .tableName = "questions_types"
};


PREPARE(
    [] (pqxx::connection& conn) {
        QuestionTypes{}.prepareCRUD(conn);
        QuestionType::types(&conn);

        QuestionType::WithChoiceAnswers.load();
    }
)


QuestionType QuestionType::WithChoiceAnswers{"with_choice_answers"sv};


QuestionType::QuestionType(string_view name)
    : id_(-1)
    , name_{name}
{}


QuestionType::QuestionType(Entity const& e)
    : id_{e.get<Id>("id")}
    , name_{e.get<string>("name")}
{}


Id QuestionType::id() const noexcept {
    return id_;
}


string const& QuestionType::name() const noexcept {
    return name_;
}


void QuestionType::load() {
    *this = byName(name_);
}


bool operator==(QuestionType const& lhs, QuestionType const& rhs) noexcept {
    return lhs.id() == rhs.id();
}


bool operator!=(QuestionType const& lhs, QuestionType const& rhs) noexcept {
    return not (lhs == rhs);
}


vector<QuestionType> const& QuestionType::types(connection* conn) {
    static auto types_ = [&] {
        work txn{*conn};
        return QuestionTypes{&txn}.getAll();
    }();
    return types_;
}


QuestionType const& QuestionType::byId(Id id) {
    static auto idToQuestionType = [id] {
        map<Id, QuestionType const*> res{};

        for (auto& type : types()) {
            res[type.id()] = &type;
        }
        return res;
    }();
    return *idToQuestionType.at(id);
}


QuestionType const& QuestionType::byName(string_view name) {
    static auto idToName = [&] {
        map<string, QuestionType const*> res{};

        for (auto& type : types()) {
            res[type.name()] = &type;
        }
        return res;
    }();
    return *idToName.at(string{name});
}


void to_json(json& j, QuestionType const& type) {
    j["id"] = type.id();
    j["name"] = type.name();
}