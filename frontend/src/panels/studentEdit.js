import { useState, useEffect } from 'react';
import { Edit3 } from 'lucide-react';

import { createStudent, updateStudent, getStudentDataById } from '../api/students';
import { getGroups, getGroupById } from '../api/groups';

import EntityPickerPanel from '../panels/entityPicker';
import UserProfileEditPanel from '../panels/userProfileEdit';
import ErrorMessage from '../components/errorMessage';
import { useAccess } from '../context/access';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';

export default function StudentEditPanel({ student, onClose, onSaved, defaultGroup }) {
    const isNew = !student;

    const [profile, setProfile] = useState(student || {});
    const [showProfilePanel, setShowProfilePanel] = useState(isNew);

    const [group, setGroup] = useState(student?.group || defaultGroup || null);
    const [enrollmentDate, setEnrollmentDate] = useState('');

    const [showGroupPicker, setShowGroupPicker] = useState(false);
    const [error, setError] = useState(null);

    const { roles } = useAccess();

    useEffect(() => {
        if (!isNew) {
            const userId = student?.user_id || profile?.id || student?.id;
            if (userId) {
                (async () => {
                    try {
                        const data = await getStudentDataById(userId);
                        setEnrollmentDate(data.enrollment_date || '');

                        if (data.group) setGroup(data.group);
                        else if (data.group_id) {
                            const g = await getGroupById(data.group_id);
                            setGroup(g);
                        }
                    } catch (err) {
                        console.error('Ошибка загрузки данных студента:', err.message);
                    }
                })();
            }
        } else if (defaultGroup) {
            setGroup(defaultGroup);
        }
    }, [student, isNew, defaultGroup, profile?.id]);

    const handleSave = async (e) => {
        e.preventDefault();
        setError(null);

        try {
            const payload = {
                ...profile,
                role_id: roles.student.id,
                group_id: group?.id,
                enrollment_date: enrollmentDate,
            };

            const userId = student?.user_id || profile?.id || student?.id;

            if (isNew) {
                await createStudent(payload);
            } else {
                await updateStudent(userId, payload);
            }

            onSaved && onSaved();
        } catch (err) {
            console.error('Ошибка при сохранении студента:', err.message);
            setError('Не удалось сохранить данные студента');
        }
    };

    if (showProfilePanel) {
        return (
            <UserProfileEditPanel
                profile={profile}
                isNew={isNew}
                onClose={() => setShowProfilePanel(false)}
                onSave={(updatedProfile) => {
                    setProfile(updatedProfile);
                    setShowProfilePanel(false);
                }}
            />
        );
    }

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div className="entity-panel" onClick={(e) => e.stopPropagation()}>
                    <div className="entity-header">
                        <h2 className="entity-title">
                            {isNew
                                ? 'Добавление студента'
                                : `${profile.surname || student?.surname} ${profile.name || student?.name} ${profile.middle_name || student?.middle_name || ''}`}
                        </h2>
                        <button
                            className="entity-close"
                            onClick={onClose}
                        >
                            ×
                        </button>
                    </div>

                    <form onSubmit={handleSave} className="entity-form">
                        <label className="entity-label">Группа:</label>
                        <div className="input-with-button">
                            <input
                                type="text"
                                value={group?.name || 'Неназначена'}
                                readOnly
                            />
                            <button
                                type="button"
                                className="edit-small-btn"
                                onClick={() => setShowGroupPicker(true)}
                                title="Выбрать группу"
                            >
                                <Edit3 size={16} />
                            </button>
                        </div>

                        <label className="entity-label">Дата зачисления:</label>
                        <input
                            type="date"
                            value={enrollmentDate}
                            onChange={(e) => setEnrollmentDate(e.target.value)}
                            required
                        />

                        <div className="entity-actions">
                            <button type="submit" className="entity-save">
                                Сохранить
                            </button>

                            {!isNew && (
                                <button
                                    type="button"
                                    className="entity-edit"
                                    onClick={() => setShowProfilePanel(true)}
                                >
                                    Редактировать профиль
                                </button>
                            )}

                            <button
                                type="button"
                                className="entity-cancel"
                                onClick={onClose}
                            >
                                Отмена
                            </button>
                        </div>
                    </form>
                </div>
            </div>

            {showGroupPicker && (
                <EntityPickerPanel
                    title="Выберите группу"
                    fetchItems={getGroups}
                    student={(g) => g.name}
                    onSelect={(g) => setGroup(g)}
                    onClose={() => setShowGroupPicker(false)}
                />
            )}

            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}
        </>
    );
}
