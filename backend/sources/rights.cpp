#include "../headers/rights.hpp"
#include "../headers/user.hpp"
#include "../headers/course.hpp"
#include "../headers/request_context.hpp"

bool IMySelf(Request& req, Transaction& txn) {
    auto& ctx = req.context();
    return ctx.user().id() == ctx.pathParam<Id>("user_id");
}


bool courseAuthor(Request& req, Transaction& txn) {
    auto& ctx = req.context();
    if (ctx.user().role() != Role::teacher) {
        return false;
    }

    auto id = ctx.pathParam<int>("course_id");
    auto course = Courses{txn}.getById(id);

    return ctx.user().id() == course.authorId();
}


bool courseTeacher(Request& req, Transaction& txn) {
    auto& ctx = req.context();
    auto id = ctx.pathParam<Id>("course_id");
    auto courseTeachers = txn.selectFunc("get_teachers_by_course")(id);

    for (User teacher : courseTeachers) {
        if (teacher.id() == ctx.user().id()) {
            return true;
        }
    }
    return false;
}