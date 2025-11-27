import { useState, useEffect } from 'react';
import { useAuth } from '../context/auth';

import {
    deleteTeacher,
    getTeacherDataById,
    getTeacherSubjects,
    getTeacherCourses,
} from '../api/teachers';

import TeacherEditPanel from '../panels/teacherEdit';
import SubjectViewPanel from '../panels/subjectView';
import ErrorMessage from '../components/errorMessage';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityView.css';

export default function TeacherViewPanel({ item, onClose, onUpdated, readOnly = false }) {
    const teacher = item;
    const { user } = useAuth();

    const [showEdit, setShowEdit] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);

    const [teacherData, setTeacherData] = useState(null);
    const [subjects, setSubjects] = useState([]);
    const [courses, setCourses] = useState([]);

    const [selectedSubject, setSelectedSubject] = useState(null);
    const [error, setError] = useState(null);

    useEffect(() => {
        if (!teacher?.id) return;

        const loadData = async () => {
            try {
                const data = await getTeacherDataById(teacher.id);
                setTeacherData(data);

                const subj = await getTeacherSubjects(teacher.id);
                setSubjects(subj || []);

                const crs = await getTeacherCourses(teacher.id);
                setCourses(crs || []);

            } catch (err) {
                setError(err.message || 'Ошибка загрузки данных преподавателя');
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
        <div className="entity-overlay" onClick={onClose}>
            <div className="entity-panel" onClick={(e) => e.stopPropagation()}>

                <div className="entity-header">
                    <h2 className="entity-title">
                        {teacher.surname} {teacher.name} {teacher.middle_name}
                    </h2>
                    <button
                        className="entity-close"
                        onClick={onClose}
                    >
                        ×
                    </button>
                </div>

                {/* <button className="entity-close" onClick={onClose}>×</button>

                <div className="entity-title">
                    {teacher.surname} {teacher.name} {teacher.middle_name}
                </div> */}

                <div className="entity-description">
                    <strong>Должность:</strong>{' '}
                    {teacherData?.position || <span className="entity-empty">Не указана</span>}
                </div>

                <div className="entity-description">
                    <strong>Учёная степень:</strong>{' '}
                    {teacherData?.academic_degree || <span className="entity-empty">Не указана</span>}
                </div>

                <div className="entity-description">
                    <strong>Учёное звание:</strong>{' '}
                    {teacherData?.academic_rank || <span className="entity-empty">Не указано</span>}
                </div>

                <div className="entity-description">
                    <strong>Преподаваемые предметы:</strong>{' '}
                    {subjects.length ? (
                        subjects.map((s, i) => (
                            <span key={s.id}>
                                <span
                                    className="entity-link"
                                    onClick={() => setSelectedSubject(s)}
                                >
                                    {s.name}
                                </span>
                                {i < subjects.length - 1 && ', '}
                            </span>
                        ))
                    ) : (
                        <span className="entity-empty">не найдено</span>
                    )}
                </div>

                <div className="entity-description">
                    <strong>Курсы:</strong>{' '}
                    {courses.length ? (
                        courses.map((c, i) => (
                            <span key={c.id}>
                                <span className="entity-link">{c.name}</span>
                                {i < courses.length - 1 && ', '}
                            </span>
                        ))
                    ) : (
                        <span className="entity-empty">не найдено</span>
                    )}
                </div>

                {!readOnly && user?.role_id && (
                    <div className="entity-actions">
                        <button className="entity-edit" onClick={() => setShowEdit(true)}>
                            Редактировать
                        </button>
                        <button className="entity-delete" onClick={() => handleDelete('no')}>
                            Удалить
                        </button>
                    </div>
                )}

                {confirmDelete && (
                    <div className="entity-confirm">
                        <p>Существуют связанные записи. Удалить преподавателя?</p>
                        <div className="entity-confirm-buttons">
                            <button className="confirm-yes" onClick={() => handleDelete('yes')}>
                                Да
                            </button>
                            <button className="confirm-no" onClick={() => setConfirmDelete(false)}>
                                Нет
                            </button>
                        </div>
                    </div>
                )}

                {error && !confirmDelete && (
                    <ErrorMessage message={error} onClose={() => setError(null)} />
                )}
            </div>

            {selectedSubject && (
                <SubjectViewPanel
                    item={selectedSubject}
                    readOnly
                    onClose={() => setSelectedSubject(null)}
                />
            )}
        </div>
    );
}
