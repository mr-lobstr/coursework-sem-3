#include "../headers/question.hpp"
#include "../headers/format_literal.hpp"
#include "../headers/macros.hpp"
#include "../headers/question.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

METADATA(Questions) {
    .entityName = "question",
    .tableName = "questions",
    .allColumns = {
        "type_id"
      , "test_id"
      , "text"
      , "max_points"
      , "specification"
      , "right_answer"
    }
};

namespace {

PREPARE(
    [] (connection& conn) {
        Questions{}.prepareCRUD(conn);
    }
);

}


Question& Question::id(Id id) {
    set("id", id);
    return *this;
}


Id Question::typeId() const {
    return get<Id>("type_id");
}


QuestionType const& Question::type() const {
    return QuestionType::byId(typeId());
}


Question& Question::type(QuestionType const& qType) {
    set("type_id", qType.id());
    return *this;
}


Question& Question::testId(Id id) {
    set("test_id", id);
    return *this;
}


Id Question::testId() const {
    return get<Id>("test_id");
}


Question& Question::number(unsigned number) {
    set("number", number);
    return *this;
}


Id Question::number() const {
    return get<unsigned>("number");
}


Question& Question::text(string_view text) {
    set("text", text);
    return *this;
}

string Question::text() const {
    return get<string>("text");
}


Question& Question::maxPoints(int points) {
    set("max_points", points);
    return *this;
}


int Question::maxPoints() const {
    return get<int>("max_points");
}


Question& Question::specification(json const& j) {
    set("specification", j);
    return *this;
}


json Question::specification() const {
    return get<json>("specification");
}


Question& Question::rightAnswer(json const& j) {
    set("right_answer", j);
    return *this;
}


json Question::rightAnswer() const {
    return get<json>("right_answer");
}


using AnswerChecker = function<AnswerResult(Question const&, Answer const&)>;


AnswerResult multiple_choice(Question const&, Answer const&);


AnswerResult Question::checkAnswer(Answer const& answer) const {
    static map<string, AnswerChecker> checkers {
        {"with_choice_answers", multiple_choice}
    };

    return checkers.at(type().name())(*this, answer);
}


AnswerResult multiple_choice(Question const& question, Answer const& answer) {
    auto userLabels = answer.answer().get<vector<int>>();
    auto rightLabels = question.rightAnswer().get<vector<int>>();

    AnswerResult res;
    long rightsCnt = 0;
    json details{};

    for (auto label : userLabels) {
        auto right = in(label, rightLabels);

        rightsCnt += right;
        details.push_back({label, right});
    }

    auto spec = question.specification();

    if (in("minus_for_incorrect", spec)) {
        if (spec["minus_for_incorrect"].get<bool>()) {
            auto incorrect = rightLabels.size() - rightsCnt;
            rightsCnt -= incorrect;
        }
    }

    if (in("all_or_nothing", spec)) {
        if (spec["all_or_nothing"].get<bool>()) {
            if (rightLabels.size() != rightsCnt) {
                rightsCnt = 0;
            }
        }
    }

    res.details(details);
    res.answerId(answer.id());

    auto percentage = rightsCnt / (double) rightLabels.size() * 100;
    res.percentage(percentage);
    res.points(question.maxPoints() * percentage);

    return res;
}