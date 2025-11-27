import { useMemo } from "react";
import CourseCard from "../components/courseCard";

import "../panels-styles/courseList.css";

export default function CourseListPanel({
    courses,
    subjects,
    authors,
    search,
    semester,
    subject,
    onOpenCourse,
    onOpenSubject,
    onOpenAuthor
}) {

    /* ==== FILTERING ==== */
    const filteredCourses = useMemo(() => {
        return courses.filter(c => {
            if (search && !c.name.toLowerCase().includes(search.toLowerCase()))
                return false;

            if (semester !== "all" && c.semester_number !== Number(semester))
                return false;

            if (subject !== "all" && c.subject_id !== Number(subject))
                return false;

            return true;
        });
    }, [courses, search, semester, subject]);


    return (
        <div className="course-list-panel">

            {filteredCourses.length ? (
                <div className="course-list-grid">
                    {filteredCourses.map(course => (
                        <CourseCard
                            key={course.id}
                            course={course}
                            subject={subjects[course.subject_id]}
                            author={authors[course.author_id]}
                            isAuthor={false} /* студенты не авторы */
                            onOpenCourse={() => onOpenCourse(course.id)}
                            onOpenSubject={() => onOpenSubject(course.subject_id)}
                            onOpenAuthor={() => onOpenAuthor(course.author_id)}
                        />
                    ))}
                </div>
            ) : (
                <div className="course-list-empty">Курсов не найдено</div>
            )}

        </div>
    );
}
