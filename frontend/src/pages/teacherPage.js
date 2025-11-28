import { useEffect, useMemo, useState } from 'react';
import { useNavigate } from 'react-router-dom';
import { useAuth } from '../context/auth';

import { getTeacherCourses } from '../api/courses';
import { getSubjectById } from '../api/subjects';
import { getUserById } from '../api/users';

import { CourseListPanel, CourseEditPanel } from '../panels/coursePanels';
import { SubjectViewPanel } from '../panels/subjectPanels';
import { TeacherViewPanel } from '../panels/teacherPanels';

import ErrorMessage from '../components/errorMessage';

import '../pages-styles/teacherPage.css';
import '../components-styles/courseCard.css';

export default function TeacherPage() {
    const { user } = useAuth();
    const navigate = useNavigate();

    const [courses, setCourses] = useState([]);
    const [subjects, setSubjects] = useState({});
    const [authors, setAuthors] = useState({});

    const [loading, setLoading] = useState(false);
    const [error, setError] = useState(null);

    const [search, setSearch] = useState('');
    const [semesterFilter, setSemesterFilter] = useState('all');
    const [subjectFilter, setSubjectFilter] = useState('all');

    const [selectedSubject, setSelectedSubject] = useState(null);
    const [selectedTeacher, setSelectedTeacher] = useState(null);
    const [showCreatePanel, setShowCreatePanel] = useState(false);

    const loadData = async () => {
        if (!user) return;

        setLoading(true);
        try {
            const list = await getTeacherCourses(user.id);
            setCourses(list);

            const subjMap = {};
            const authorMap = {};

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
            setError('Не удалось загрузить курсы преподавателя');
        } finally {
            setLoading(false);
        }
    };

    useEffect(() => {
        loadData();
    }, [user?.id]);

    const uniqueSemesters = useMemo(() => {
        return [...new Set(courses.map(c => c.semester_number))].sort((a, b) => a - b);
    }, [courses]);

    const openCourse = (id) => navigate(`/teacher-page/courses/${id}`);
    const openSubject = (id) => subjects[id] && setSelectedSubject(subjects[id]);
    const openAuthor = (id) => authors[id] && setSelectedTeacher(authors[id]);

    return (
        <div className="courses-container">

            {/* HEADER */}
            <div className="courses-header">
                <h2>Мои курсы</h2>

                <button
                    className="courses-add-btn"
                    onClick={() => setShowCreatePanel(true)}
                >
                    + Создать курс
                </button>
            </div>

            {/* CONTROLS — остаются здесь */}
            <div className="courses-controls">

                <input
                    type="text"
                    placeholder="Поиск по названию..."
                    className="courses-search"
                    value={search}
                    onChange={(e) => setSearch(e.target.value)}
                />

                <select
                    value={semesterFilter}
                    onChange={(e) => setSemesterFilter(e.target.value)}
                    className="courses-select"
                >
                    <option value="all">Все семестры</option>
                    {uniqueSemesters.map(sem => (
                        <option key={sem} value={sem}>
                            {sem}-й семестр
                        </option>
                    ))}
                </select>

                <select
                    value={subjectFilter}
                    onChange={(e) => setSubjectFilter(e.target.value)}
                    className="courses-select"
                >
                    <option value="all">Все предметы</option>
                    {Object.values(subjects).map(s => (
                        <option key={s.id} value={s.id}>
                            {s.name}
                        </option>
                    ))}
                </select>
            </div>

            {/* MAIN LIST PANEL */}
            {loading ? (
                <div>Загрузка...</div>
            ) : (
                <CourseListPanel
                    courses={courses}
                    subjects={subjects}
                    authors={authors}
                    search={search}
                    semester={semesterFilter}
                    subject={subjectFilter}
                    onOpenCourse={openCourse}
                    onOpenSubject={openSubject}
                    onOpenAuthor={openAuthor}
                />
            )}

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

            {/* CREATE COURSE */}
            {showCreatePanel && (
                <CourseEditPanel
                    onClose={() => setShowCreatePanel(false)}
                    onSaved={() => {
                        setShowCreatePanel(false);
                        loadData();
                    }}
                />
            )}

            {/* ERRORS */}
            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}

        </div>
    );
}
