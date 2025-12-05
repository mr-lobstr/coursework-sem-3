import { useEffect, useState } from 'react';
import { useParams, useNavigate } from 'react-router-dom';
import { useAuth } from '../context/auth';
import { useAccess } from '../context/access';
import { ChevronLeft } from "lucide-react";

import {
    getCourseById,
    deleteCourse,
    getCourseGroups,
    getCourseTeachers,
    addTeacherToCourse,
    removeTeacherFromCourse,
    addGroupToCourse,
    removeGroupFromCourse
} from '../api/courses';

import { getSubjectById } from '../api/subjects';
import { getUsers } from '../api/users';
import { getGroups } from '../api/groups';
import { getTestsByCourse } from '../api/tests';

import { TeacherViewPanel } from '../panels/teacherPanels';
import { GroupViewPanel } from '../panels/groupPanels';
import { SubjectViewPanel } from '../panels/subjectPanels';
import { CourseEditPanel } from '../panels/coursePanels';
import { EntityPickerPanel } from '../panels/entityPanels';
import { TestEditPanel } from '../panels/testPanels'

import TestCard from '../components/testCard';
import ErrorMessage from '../components/errorMessage';

import '../pages-styles/coursePage.css';

export default function CoursePage() {
    const { id } = useParams();
    const navigate = useNavigate();
    const { user } = useAuth();
    const { roles, userRoleIs } = useAccess();

    const [course, setCourse] = useState(null);
    const [subject, setSubject] = useState(null);
    const [teachers, setTeachers] = useState([]);
    const [groups, setGroups] = useState([]);
    const [tests, setTests] = useState([]);

    const [selectedTeacher, setSelectedTeacher] = useState(null);
    const [selectedGroup, setSelectedGroup] = useState(null);
    const [selectedSubject, setSelectedSubject] = useState(null);
    const [selectedTestToEdit, setSelectedTestToEdit] = useState(null);

    const [showEdit, setShowEdit] = useState(false);
    const [showTeacherPicker, setShowTeacherPicker] = useState(false);
    const [showGroupPicker, setShowGroupPicker] = useState(false);

    const [confirmDelete, setConfirmDelete] = useState(false);
    const [error, setError] = useState(null);

    const isTeacher = roles?.teacher && userRoleIs(roles.teacher);
    const isStudent = roles?.student && userRoleIs(roles.student);

    const isAuthorTeacher = user?.id === course?.author_id;
    const isTeacherOfCourse = teachers.some(t => t.id === user.id);

    const loadData = async () => {
        try {
            const c = await getCourseById(id);
            const subj = await getSubjectById(c.subject_id);

            setCourse({ ...c, subject: subj });
            setSubject(subj);

            setTeachers(await getCourseTeachers(id));
            setGroups(await getCourseGroups(id));
            setTests(await getTestsByCourse(id));

            setError(null);
        } catch {
            setError('Ошибка загрузки данных курса');
        }
    };

    useEffect(() => {
        loadData();
    }, [id]);

    const handleDelete = async (cascade = 'no') => {
        try {
            await deleteCourse(id, cascade);
            navigate('/teacher-page/courses');
        } catch (err) {
            setError(err.message);
            setConfirmDelete(true);
        } 
    };

    const handleAddTeacher = async (teacherId) => {
        if (teachers.some(t => t.id === teacherId)) {
            setError("Этот преподаватель уже назначен на курс");
            return;
        }
        try {
            await addTeacherToCourse(id, teacherId);
            loadData();
        } catch {
            setError('Ошибка добавления преподавателя');
        }
    };

    const handleRemoveTeacher = async (teacherId) => {
        try {
            await removeTeacherFromCourse(id, teacherId);
            loadData();
        } catch {
            setError('Ошибка удаления преподавателя');
        }
    };

    const handleAddGroup = async (groupId) => {
        if (groups.some(g => g.id === groupId)) {
            setError("Эта группа уже добавлена в курс");
            return;
        }
        try {
            await addGroupToCourse(id, groupId);
            loadData();
        } catch {
            setError('Ошибка добавления группы');
        }
    };

    const handleRemoveGroup = async (groupId) => {
        try {
            await removeGroupFromCourse(id, groupId);
            loadData();
        } catch {
            setError('Ошибка удаления группы');
        }
    };

    const handleOpenTest = (testId) => {
        navigate(`/teacher-page/courses/${course.id}/tests/${testId}`);
    };

    if (!course) return null;

    const backRoute = isTeacher ? '/teacher-page/courses' : '/student-page';

    return (
        <div className="course-page">

            <div className="course-header-row">
                <button
                    className="course-back-btn"
                    onClick={() => navigate(backRoute)}
                >
                    <ChevronLeft size={30} />
                </button>

                <div className="course-header-text">
                    <h1>{course.name}</h1>
                </div>

                {isAuthorTeacher && (
                    <div className="course-header-actions">
                        <button className="course-edit-btn" onClick={() => setShowEdit(true)}>
                            Редактировать
                        </button>
                        <button className="course-delete-btn" onClick={() => handleDelete('no')}>
                            Удалить
                        </button>
                    </div>
                )}
            </div>

            <div className="course-meta">
                <div className="course-meta-line">
                    {subject ? (
                        <span
                            className="link-like"
                            onClick={() => setSelectedSubject(subject)}
                        >
                            {subject.name}
                        </span>
                    ) : 'Загрузка...'}

                    <span>—</span>

                    <span>{course.semester_number}-й семестр</span>
                </div>
            </div>


            {error && !confirmDelete && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}

            {confirmDelete && (
                <div className="qdel-overlay">
                    <div className="qdel-panel">
                        <h3 className="qdel-title">Удалить c зависимостями?</h3>
                        <p className="qdel-message">
                            Есть связанные данные. Удалить принудительно?
                        </p>
                        <div className="qdel-actions">
                            <button
                                className="qdel-btn qdel-confirm"
                                onClick={() => handleDelete('yes')}
                            >
                                Да
                            </button>
                            <button
                                className="qdel-btn qdel-cancel"
                                onClick={() => setConfirmDelete(false)}
                            >
                                Нет
                            </button>
                        </div>
                    </div>
                </div>
            )}

            <div className="course-main-grid">

                <div className="course-left-column">

                    <div className="course-block">
                        <div className="block-title-row">
                            <h3>Преподаватели</h3>

                            {isTeacherOfCourse && (
                                <button
                                    className="mini-add-btn"
                                    onClick={() => setShowTeacherPicker(true)}
                                >
                                    +
                                </button>
                            )}
                        </div>

                        <div className="course-tags">
                            {teachers.length ? (
                                teachers.map(t => (
                                    <div
                                        key={t.id}
                                        className={
                                            'course-tag-teacher' +
                                            (t.id === course.author_id ? ' author-tag' : '')
                                        }
                                        onClick={() => setSelectedTeacher(t)}
                                    >
                                        {t.surname} {t.name[0]}. {t.middle_name ? t.middle_name[0] + '.' : ''}

                                        {isTeacherOfCourse && t.id !== course.author_id && (
                                            <span
                                                className="tag-remove"
                                                onClick={(e) => {
                                                    e.stopPropagation();
                                                    handleRemoveTeacher(t.id);
                                                }}
                                            >
                                                ×
                                            </span>
                                        )}
                                    </div>
                                ))
                            ) : (
                                <div className="course-empty">Преподаватели не назначены</div>
                            )}
                        </div>
                    </div>


                    <div className="course-block">
                        <div className="block-title-row">
                            <h3>Группы</h3>

                            {isTeacherOfCourse && (
                                <button
                                    className="mini-add-btn"
                                    onClick={() => setShowGroupPicker(true)}
                                >
                                    +
                                </button>
                            )}
                        </div>


                        <div className="course-tags">
                            {groups.length ? (
                                groups.map(g => (
                                    <div
                                        key={g.id}
                                        className="course-tag-group"
                                        onClick={() => setSelectedGroup(g)}
                                    >
                                        {g.name}

                                        {isTeacherOfCourse && (
                                            <span
                                                className="tag-remove"
                                                onClick={(e) => {
                                                    e.stopPropagation();
                                                    handleRemoveGroup(g.id);
                                                }}
                                            >
                                                ×
                                            </span>
                                        )}
                                    </div>
                                ))
                            ) : (
                                <div className="course-empty">Группы не назначены</div>
                            )}
                        </div>
                    </div>
                </div>

                <div className="course-right-column">
                    <div className="course-block">
                        <h3>Описание курса</h3>
                        <div className="course-description">
                            {course.description || <i>Описание отсутствует</i>}
                        </div>
                    </div>
                </div>
            </div>

            <div className="course-tests-section">

                <div className="tests-header-row">
                    <div className="tests-title">Тесты</div>

                    {isTeacherOfCourse && (
                        <button
                            className="tests-add-btn"
                            onClick={() => { setSelectedTestToEdit(true); }}
                        >
                            Добавить тест
                        </button>
                    )}
                </div>

                {tests.length ? (
                    <div className="tests-grid">
                        {tests.map(t => (
                            <TestCard
                                key={t.id}
                                test={t}
                                author={teachers.find(x => x.id === t.author_id)}
                                isAuthor={t.author_id === user.id}
                                onOpen={() => handleOpenTest(t.id)}
                                onOpenAuthor={() => setSelectedTeacher(teachers.find(x => x.id === t.author_id))}
                            />
                        ))}
                    </div>
                ) : (
                    <div className="course-empty tests-empty">Тестов нет</div>
                )}
            </div>


            {showEdit && (
                <CourseEditPanel
                    course={course}
                    onClose={() => setShowEdit(false)}
                    onSaved={() => {
                        loadData();
                        setShowEdit(false);
                    }}
                />
            )}

            {selectedTeacher && (
                <TeacherViewPanel
                    item={selectedTeacher}
                    readOnly
                    onClose={() => setSelectedTeacher(null)}
                />
            )}

            {selectedGroup && (
                <GroupViewPanel
                    item={selectedGroup}
                    readOnly
                    onClose={() => setSelectedGroup(null)}
                />
            )}

            {selectedSubject && (
                <SubjectViewPanel
                    item={selectedSubject}
                    readOnly
                    onClose={() => setSelectedSubject(null)}
                />
            )}

            {showTeacherPicker && (
                <EntityPickerPanel
                    title="Выберите преподавателя"
                    fetchItems={(params) => getUsers({ ...params, role: 'teacher' })}
                    item={(t) => `${t.surname} ${t.name} ${t.middle_name || ''}`}
                    onSelect={(t) => handleAddTeacher(t.id)}
                    onClose={() => setShowTeacherPicker(false)}
                />
            )}

            {showGroupPicker && (
                <EntityPickerPanel
                    title="Выберите группу"
                    fetchItems={getGroups}
                    item={(g) => g.name}
                    onSelect={(g) => handleAddGroup(g.id)}
                    onClose={() => setShowGroupPicker(false)}
                />
            )}

            {selectedTestToEdit && (
                <TestEditPanel
                    courseId={course.id}
                    onClose={() => setSelectedTestToEdit(null)}
                    onSaved={() => {
                        setSelectedTestToEdit(null);
                        loadData();
                    }}
                />
            )}

        </div>
    );
}
