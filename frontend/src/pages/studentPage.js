import { useEffect, useState, useMemo } from "react";
import { useNavigate } from "react-router-dom";
import { useAuth } from "../context/auth";

import {
    getStudentCurrentSemester,
    getStudentCoursesBySemester
} from "../api/students";

import { getSubjectById } from "../api/subjects";
import { getUserById } from "../api/users";

import { CourseListPanel } from "../panels/coursePanels";
import { SubjectViewPanel } from "../panels/subjectPanels";
import { TeacherViewPanel } from "../panels/teacherPanels";

import ErrorMessage from "../components/errorMessage";

import "../pages-styles/studentPage.css";

export default function StudentPage() {
    const { user } = useAuth();
    const navigate = useNavigate();

    const [currentSemester, setCurrentSemester] = useState(null);
    const [selectedSemester, setSelectedSemester] = useState(null);

    const [courses, setCourses] = useState([]);

    const [subjects, setSubjects] = useState({});
    const [authors, setAuthors] = useState({});

    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    const [search, setSearch] = useState("");

    const [selectedSubject, setSelectedSubject] = useState(null);
    const [selectedTeacher, setSelectedTeacher] = useState(null);

    // === LOAD CURRENT SEMESTER ===
    useEffect(() => {
        if (!user) return;

        const load = async () => {
            setLoading(true);
            try {
                const sem = await getStudentCurrentSemester();
                setCurrentSemester(sem.semester);
                setSelectedSemester(sem.semester);
                setError(null);
            } catch (err) {
                setError(err.message || "Не удалось загрузить данные");
            } finally {
                setLoading(false);
            }
        };

        load();
    }, [user]);

    // === LOAD COURSES AND METADATA (SUBJECTS / AUTHORS) ===
    useEffect(() => {
        if (!selectedSemester) return;

        const loadCourses = async () => {
            setLoading(true);
            try {
                const list = await getStudentCoursesBySemester(selectedSemester);
                setCourses(list);

                const subjMap = {};
                const authorMap = {};

                // точно как на TeacherPage
                for (const c of list) {
                    if (c.subject_id && !subjMap[c.subject_id]) {
                        subjMap[c.subject_id] = await getSubjectById(c.subject_id);
                    }
                    if (c.author_id && !authorMap[c.author_id]) {
                        authorMap[c.author_id] = await getUserById(c.author_id);
                    }
                }

                setSubjects(subjMap);
                setAuthors(authorMap);

                setError(null);
            } catch {
                setError("Не удалось загрузить курсы за семестр");
            } finally {
                setLoading(false);
            }
        };

        loadCourses();
    }, [selectedSemester]);

    // === FILTERED LIST ===
    const filtered = useMemo(() => {
        return courses.filter(c =>
            !search || c.name.toLowerCase().includes(search.toLowerCase())
        );
    }, [courses, search]);

    const semesterList = useMemo(() => {
        if (!currentSemester) return [];
        return Array.from({ length: currentSemester }, (_, i) => i + 1);
    }, [currentSemester]);

    const openSubject = (id) =>
        subjects[id] && setSelectedSubject(subjects[id]);

    const openAuthor = (id) =>
        authors[id] && setSelectedTeacher(authors[id]);

    const openCourse = (id) => navigate(`/teacher-page/courses/${id}`);


    if (!user || (loading && !currentSemester)) {
        return <div className="student-loading">Загрузка...</div>;
    }

    return (
        <div className="student-page">

            <h1 className="student-title">Курсы</h1>

            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}

            {/* SEMESTER TABS */}
            <div className="student-semester-tabs">
                {semesterList.map(sem => {
                    const isCurrent = sem === currentSemester;
                    const isActive = sem === selectedSemester;

                    return (
                        <div
                            key={sem}
                            className={
                                "sem-tab " +
                                (isCurrent ? "sem-current " : "") +
                                (isActive ? "sem-active " : "")
                            }
                            onClick={() => setSelectedSemester(sem)}
                        >
                            {isActive ? `${sem} семестр` : sem}
                        </div>
                    );
                })}
            </div>

            {/* SEARCH */}
            <input
                type="text"
                className="student-search"
                placeholder="Поиск по названию..."
                value={search}
                onChange={e => setSearch(e.target.value)}
            />

            {/* MAIN LIST PANEL */}
            <CourseListPanel
                courses={filtered}
                subjects={subjects}
                authors={authors}
                search={search}
                semester={selectedSemester}
                subject={"all"}
                onOpenCourse={openCourse}
                onOpenSubject={openSubject}
                onOpenAuthor={openAuthor}
            />

            {/* SUBJECT VIEW */}
            {selectedSubject && (
                <SubjectViewPanel
                    item={selectedSubject}
                    readOnly
                    onClose={() => setSelectedSubject(null)}
                />
            )}

            {/* TEACHER VIEW */}
            {selectedTeacher && (
                <TeacherViewPanel
                    item={selectedTeacher}
                    readOnly
                    onClose={() => setSelectedTeacher(null)}
                />
            )}

        </div>
    );
}
