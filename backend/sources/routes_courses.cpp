#include "../headers/routes_tools.hpp"
#include "../headers/course.hpp"
#include "../headers/subject.hpp"

using namespace std;
using namespace pqxx;

namespace {

ROUTE(GET, "/courses/:course_id")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("course_id");
            return {
                Courses{txn}.getById(id)
            };
        }
    );


ROUTE(GET, "/courses")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            Query query = Courses{txn}.get();
            params params{};

            if (auto like = ctx.urlParam("like", ""s); like != "") {
                query.add().where("name LIKE '%' || $1 || '%'");
                params.append(like);
            }

            if (auto column = ctx.urlParam("sort", ""s); column != "") {
                auto order = ctx.urlParam("sort_order", "ASC"s);
                query.add().order(column, order);
            }

            return {
                Course::toArray(query(params))
            };
        }
    );


void addTeacherToCourse(Transaction& txn, Id courseId, Id teacherId) {
    txn.insert(
        "courses_teachers"
    ).values(
        {"course_id", "teacher_id"}
    )(
        courseId, teacherId
    );
}


ROUTE(POST, "/courses")
    .authorize(checkAccessToken)
    .roleRight(Role::teacher)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            Course course = req.jBody();
            auto authorId = ctx.user().id();
            course.authorId(authorId);
            
            auto id = Courses{txn}.post(course);
            addTeacherToCourse(txn, id, authorId);
            return {{{"id", id}}, 201};
        }
    ).catchSqlErr( 
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "course with this name already exist"
                };
            }
        }
    );


ROUTE(PUT, "/courses/:course_id")
    .authorize(checkAccessToken)
    .right("course_author", courseAuthor)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("course_id");
            Courses{txn}.update(id, req.jBody());

            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "course with this name already exist"
                };
            }
        }
    );    


ROUTE(DELETE, "/courses/:course_id")
    .authorize(checkAccessToken)
    .right("course_author", courseAuthor)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<int>("course_id");
            auto cascade = ctx.urlParam("cascade", "no"s);

            if (cascade == "yes") {
                Courses{txn}.deleteCascade(id);
            } else {
                Courses{txn}.delete_(id);
            }
            
            return {200};
        }
    ).catchSqlErr(
        [] (Request& req, string_view errCode) {
            if (errCode == "23505") {
                throw Conflict {
                    "fail delete, there are related to him"
                    "groups, teachers, subjects or tests"
                };
            }
        }
    );


ROUTE(POST, "/courses/:course_id/teachers/:teacher_id")
    .authorize(checkAccessToken)
    .right("course_author", courseAuthor)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto courseId = ctx.pathParam<Id>("course_id");
            auto teacherId = ctx.pathParam<Id>("teacher_id");
            
            addTeacherToCourse(txn, courseId, teacherId);
            return {201};
        }
    );


ROUTE(DELETE, "/courses/:course_id/teachers/:teacher_id")
    .authorize(checkAccessToken)
    .right("course_author", courseAuthor)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto courseId = ctx.pathParam<Id>("course_id");
            auto teacherId = ctx.pathParam<Id>("teacher_id");
            
            txn.delete_("courses_teachers")
                .where("course_id = $1 AND teacher_id = $2")
                (courseId, teacherId);

            return {200};
        }
    );


ROUTE(POST, "/courses/:course_id/groups/:group_id")
    .authorize(checkAccessToken)
    .right("course_author", courseAuthor)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto courseId = ctx.pathParam<Id>("course_id");
            auto groupId = ctx.pathParam<Id>("group_id");
            
            txn.insert(
                "courses_groups"
            ).values(
                {"course_id", "group_id"}
            )(
                courseId, groupId
            );
            return {201};
        }
    );


ROUTE(DELETE, "/courses/:course_id/groups/:group_id")
    .authorize(checkAccessToken)
    .right("course_author", courseAuthor)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto courseId = ctx.pathParam<Id>("course_id");
            auto groupId = ctx.pathParam<Id>("group_id");
            
            txn.delete_("courses_groups")
                .where("course_id = $1 AND group_id = $2")
                (courseId, groupId);

            return {200};
        }
    );


ROUTE(GET, "/courses/:course_id/groups")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<Id>("course_id");
            auto res = txn.selectFunc("get_groups_by_course")(id);
            
            return {
                Course::toArray(res)
            };
        }
    );


ROUTE(GET, "/courses/:course_id/teachers")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<Id>("course_id");
            auto res = txn.selectFunc("get_teachers_by_course")(id);
            
            return {
                User::toArray(res)
            };
        }
    );


ROUTE(GET, "/teachers/:user_id/courses")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<Id>("user_id");
            auto res = txn.selectFunc("get_courses_by_teacher")(id);
            
            return {
                Course::toArray(res)
            };
        }
    );


ROUTE(GET, "/teachers/:user_id/subjects")
    .authorize(checkAccessToken)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto id = ctx.pathParam<Id>("user_id");
            auto res = txn.selectFunc("get_subjects_by_teacher")(id);
            
            return {
                Subject::toArray(res)
            };
        }
    );

}


ROUTE(GET, "/students/current_semester")
    .authorize(checkAccessToken)
    .roleRight(Role::student)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto studentId = ctx.user().id();
            auto res = txn
                .selectFunc("get_student_current_semester")
                (studentId);

            return {
                {{"semester", res[0][0].as<int>()}}
            };
        }
    );


ROUTE(GET, "/students/courses/:semester_number")
    .authorize(checkAccessToken)
    .roleRight(Role::student)
    .logic(
        [] (Request& req, Context& ctx, Transaction& txn) -> Response {
            auto studentId = ctx.user().id();
            auto semesterNumber = ctx.pathParam<int>("semester_number");

            auto res = txn
                .selectFunc("get_student_courses_for_semester")
                (studentId, semesterNumber);

            return {
                Courses::toEntities(res)
            };
        }
    );
