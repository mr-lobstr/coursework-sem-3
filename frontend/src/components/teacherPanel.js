import { useState, useEffect } from 'react';
import { useAuth } from '../context/AuthContext';
import { deleteTeacher, getTeacherDataById } from '../api/teachers';
import { getSubjects } from '../api/subjects';
import SubjectPanel from './subjectPanel';
import TeacherEditPanel from './teacherEditPanel';
import { createApi } from '../api/api';
import '../components-styles/facultyPanel.css';

const api = createApi();

export default function TeacherPanel({ item, onClose, onUpdated, readOnly = false }) {
    const teacher = item;
    const { user } = useAuth();

    const [showEdit, setShowEdit] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);
    const [error, setError] = useState(null);

    const [teacherData, setTeacherData] = useState(null);
    const [subjects, setSubjects] = useState([]);
    const [courses, setCourses] = useState([]);
    const [selectedSubject, setSelectedSubject] = useState(null);

    // загрузка teacher_data, subjects и courses
    useEffect(() => {
        const loadData = async () => {
            try {
                const data = await getTeacherDataById(teacher.id);
                setTeacherData(data);

                const subjectsRes = await api.get(`/teachers/${teacher.id}/subjects`);
                setSubjects(subjectsRes.data || []);

                const coursesRes = await api.get(`/teachers/${teacher.id}/courses`);
                setCourses(coursesRes.data || []);
            } catch (err) {
                console.error('Ошибка загрузки данных преподавателя:', err.message);
            }
        };
        loadData();
    }, [teacher]);

    const handleDelete = async (cascade = 'no') => {
        try {
            await deleteTeacher(teacher.id, cascade);
            onUpdated && onUpdated();
            onClose();
        } catch (err) {
            setError(err.message);
            setConfirmDelete(true);
        }
    };

    const handleCloseAll = () => {
        setShowEdit(false);
        onClose();
    };

    if (showEdit) {
        return (
            <TeacherEditPanel
                teacher={teacher}
                teacherData={teacherData}
                onClose={handleCloseAll}
                onSaved={() => {
                    onUpdated && onUpdated();
                    handleCloseAll();
                }}
            />
        );
    }

    if (!teacher) return null;

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>
                <div className="faculty-title">
                    {teacher.surname} {teacher.name} {teacher.middle_name}
                </div>

                <div className="faculty-description">
                    <strong>Должность:</strong> {teacherData?.position || '—'}
                </div>

                <div className="faculty-description">
                    <strong>Учёная степень:</strong> {teacherData?.academic_degree || '—'}
                </div>

                <div className="faculty-description">
                    <strong>Учёное звание:</strong> {teacherData?.academic_rank || '—'}
                </div>

                {/* Преподаваемые предметы */}
                <div className="faculty-description">
                    <strong>Преподаваемые предметы:</strong>{' '}
                    {subjects.length ? (
                        subjects.map((subj, i) => (
                            <span key={subj.id}>
                                <span
                                    className="link-like"
                                    onClick={() => setSelectedSubject(subj)}
                                >
                                    {subj.name}
                                </span>
                                {i < subjects.length - 1 && ', '}
                            </span>
                        ))
                    ) : (
                        '—'
                    )}
                </div>

                {/* Курсы */}
                <div className="faculty-description">
                    <strong>Курсы:</strong>{' '}
                    {courses.length ? (
                        courses.map((course, i) => (
                            <span key={course.id}>
                                <span className="link-like">{course.name}</span>
                                {i < courses.length - 1 && ', '}
                            </span>
                        ))
                    ) : (
                        '—'
                    )}
                </div>

                {!readOnly && user?.role_id && (
                    <div className="faculty-actions">
                        <button className="faculty-edit" onClick={() => setShowEdit(true)}>
                            Редактировать
                        </button>
                        <button className="faculty-delete" onClick={() => handleDelete('no')}>
                            Удалить
                        </button>
                    </div>
                )}

                {confirmDelete && (
                    <div className="faculty-confirm">
                        <p>Существуют связанные записи. Всё равно удалить?</p>
                        <div className="faculty-confirm-buttons">
                            <button
                                onClick={() => handleDelete('yes')}
                                className="confirm-yes"
                            >
                                Да
                            </button>
                            <button
                                onClick={() => setConfirmDelete(false)}
                                className="confirm-no"
                            >
                                Нет
                            </button>
                        </div>
                    </div>
                )}

                {error && !confirmDelete && (
                    <div className="faculty-error">{error}</div>
                )}
            </div>

            {/* Вложенная панель предмета */}
            {selectedSubject && (
                <SubjectPanel
                    item={selectedSubject}
                    readOnly
                    onClose={() => setSelectedSubject(null)}
                />
            )}
        </div>
    );
}
