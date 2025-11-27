import { useState, useEffect } from 'react';
import { createAdmin, updateAdmin, getAdminDataById } from '../api/admins';
import UserProfileEditPanel from '../panels/userProfileEdit';
import ErrorMessage from '../components/errorMessage';
import { useAccess } from '../context/access';
import { LimitedTextarea } from '../components/limitedInput';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';

export default function AdminEditPanel({ admin, onClose, onSaved }) {
    const isNew = !admin;
    const [profile, setProfile] = useState(admin || {});
    const [position, setPosition] = useState('');
    const [showProfilePanel, setShowProfilePanel] = useState(isNew);
    const [error, setError] = useState(null);

    const { roles } = useAccess();

    useEffect(() => {
        if (!isNew && admin?.id) {
            (async () => {
                try {
                    const data = await getAdminDataById(admin.id);
                    setPosition(data.position || '');
                } catch (e) {
                    console.error('Ошибка подгрузки должности:', e.message);
                    setError('Не удалось загрузить должность администратора');
                }
            })();
        }
    }, [admin, isNew]);

    const handleSave = async (e) => {
        e.preventDefault();
        setError(null);

        try {
            const payload = {
                ...profile,
                position,
                role_id: roles.admin.id,
            };

            if (isNew) await createAdmin(payload);
            else await updateAdmin(admin.id, payload);

            onSaved && onSaved();
        } catch (e) {
            console.error('Ошибка сохранения администратора:', e.message);
            setError('Не удалось сохранить данные администратора');
        }
    };

    if (showProfilePanel) {
        return (
            <UserProfileEditPanel
                profile={profile}
                isNew={isNew}
                onClose={() => setShowProfilePanel(false)}
                onSave={(data) => {
                    setProfile(data);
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
                            ? 'Добавление администратора'
                            : `${admin.surname} ${admin.name} ${admin.middle_name || ''}`}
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
                        placeholder="Позиция"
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
                    </div>
                </form>

                {error && (
                    <ErrorMessage
                        message={error}
                        onClose={() => setError(null)}
                    />
                )}
            </div>
        </div>
    );
}
