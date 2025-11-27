import { useState, useEffect } from 'react';
import { createTeacher, updateTeacher, getTeacherDataById } from '../api/teachers';
import UserProfileEditPanel from '../panels/userProfileEdit';
import ErrorMessage from '../components/errorMessage';
import { useAccess } from '../context/access';
import { LimitedTextarea } from '../components/limitedInput';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';

export default function TeacherEditPanel({ teacher, teacherData: initialData, onClose, onSaved }) {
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
                } catch (err) {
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
                role_id: roles.teacher.id,
            };

            if (isNew) await createTeacher(payload);
            else await updateTeacher(teacher.id, payload);

            onSaved && onSaved();
        } catch (err) {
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
                    <button
                        className="entity-close"
                        onClick={onClose}
                    >
                        ×
                    </button>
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
