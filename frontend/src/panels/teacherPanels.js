import { useState, useEffect } from 'react';
import { useAuth } from '../context/auth';

import {
    createTeacher,
    updateTeacher,
    deleteTeacher,
    getTeacherDataById,
    getTeacherSubjects,
    getTeacherCourses
} from '../api/teachers';

import { UserProfileEditPanel } from '../panels/userProfilePanels';
import { SubjectViewPanel } from '../panels/subjectPanels';

import { useAccess } from '../context/access';

import ErrorMessage from '../components/errorMessage';
import { LimitedTextarea } from '../components/limitedInput';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';
import '../panels-styles/entityView.css';

export function TeacherEditPanel({ teacher, teacherData: initialData, onClose, onSaved }) {
    const isNew = !teacher;
    const [profile, setProfile] = useState(teacher || {});
    const [showProfilePanel, setShowProfilePanel] = useState(isNew);

    const [position, setPosition] = useState(initialData?.position || '');
    const [academicDegree, setAcademicDegree] = useState(initialData?.academic_degree || '');
    const [academicRank, setAcademicRank] = useState(initialData?.academic_rank || '');

    const [error, setError] = useState(null);
    const { roles } = useAccess();

    const degreeOptions = [
        { value: '', label: '— Не указана —' },
        { value: 'кандидат наук', label: 'Кандидат наук' },
        { value: 'доктор наук', label: 'Доктор наук' }
    ];

    const rankOptions = [
        { value: '', label: '— Не указано —' },
        { value: 'доцент', label: 'Доцент' },
        { value: 'профессор', label: 'Профессор' }
    ];

    useEffect(() => {
        if (teacher && !initialData) {
            (async () => {
                try {
                    const data = await getTeacherDataById(teacher.id);
                    setPosition(data.position || '');
                    setAcademicDegree(data.academic_degree || '');
                    setAcademicRank(data.academic_rank || '');
                } catch {
                    setError('Не удалось загрузить данные преподавателя');
                }
            })();
        }
    }, [teacher, initialData]);

    const handleSave = async (e) => {
        e.preventDefault();
        setError(null);

        try {
            const payload = {
                ...profile,
                position,
                academic_degree: academicDegree,
                academic_rank: academicRank,
                role_id: roles.teacher.id
            };

            if (isNew) await createTeacher(payload);
            else await updateTeacher(teacher.id, payload);

            onSaved && onSaved();
        } catch {
            setError('Не удалось сохранить данные преподавателя');
        }
    };

    if (showProfilePanel) {
        return (
            <UserProfileEditPanel
                profile={profile}
                isNew={isNew}
                onClose={() => setShowProfilePanel(false)}
                onSave={(updated) => {
                    setProfile(updated);
                    setShowProfilePanel(false);
                }}
            />
        );
    }

    return (
        <div className="entity-overlay" onClick={onClose}>
            <div className="entity-panel" onClick={(e) => e.stopPropagation()}>
                <div className="entity-header">
                    <h2 className="entity-title">
                        {isNew
                            ? 'Добавление преподавателя'
                            : `${profile.surname || ''} ${profile.name || ''} ${profile.middle_name || ''}`}
                    </h2>
                    <button className="entity-close" onClick={onClose}>×</button>
                </div>

                <form onSubmit={handleSave} className="entity-form">
                    <label className="entity-label">Должность:</label>
                    <LimitedTextarea
                        value={position}
                        onChange={(e) => setPosition(e.target.value)}
                        maxLength={100}
                        placeholder="Должность"
                    />

                    <label className="entity-label">Учёная степень:</label>
                    <select
                        value={academicDegree}
                        onChange={(e) => setAcademicDegree(e.target.value)}
                        className="entity-select-input"
                    >
                        {degreeOptions.map(opt => (
                            <option key={opt.value} value={opt.value}>{opt.label}</option>
                        ))}
                    </select>

                    <label className="entity-label">Учёное звание:</label>
                    <select
                        value={academicRank}
                        onChange={(e) => setAcademicRank(e.target.value)}
                        className="entity-select-input"
                    >
                        {rankOptions.map(opt => (
                            <option key={opt.value} value={opt.value}>{opt.label}</option>
                        ))}
                    </select>

                    <div className="entity-actions">
                        <button type="submit" className="entity-save">Сохранить</button>

                        {!isNew && (
                            <button
                                type="button"
                                className="entity-edit"
                                onClick={() => setShowProfilePanel(true)}
                            >
                                Редактировать профиль
                            </button>
                        )}

                        <button type="button" className="entity-cancel" onClick={onClose}>
                            Отмена
                        </button>
                    </div>
                </form>

                {error && (
                    <ErrorMessage message={error} onClose={() => setError(null)} />
                )}
            </div>
        </div>
    );
}

export function TeacherViewPanel({ item, onClose, onUpdated, readOnly = false }) {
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

        const load = async () => {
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

        load();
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
                    <button className="entity-close" onClick={onClose}>×</button>
                </div>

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

                {/* {confirmDelete && (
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
                )} */}

                {!readOnly && confirmDelete && (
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
