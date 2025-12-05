import { useState, useEffect } from 'react';
import { createAdmin, updateAdmin, getAdminDataById, deleteAdmin } from '../api/admins';
import { useAccess } from '../context/access';
import { useAuth } from '../context/auth';

import { UserProfileEditPanel} from '../panels/userProfilePanels';

import { LimitedTextarea } from '../components/limitedInput';
import ErrorMessage from '../components/errorMessage';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';
import '../panels-styles/entityView.css';

export function AdminEditPanel({ admin, onClose, onSaved }) {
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
        } catch {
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
                    <button className="entity-close" onClick={onClose}>×</button>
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

export function AdminViewPanel({ item, onClose, onUpdated, readOnly = false }) {
    const admin = item;
    const { user } = useAuth();
    const [showEdit, setShowEdit] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);
    const [error, setError] = useState(null);
    const [position, setPosition] = useState('');

    useEffect(() => {
        const loadAdminData = async () => {
            try {
                const data = await getAdminDataById(admin.id);
                setPosition(data.position);
            } catch {}
        };
        loadAdminData();
    }, [admin]);

    const handleDelete = async (cascade = 'no') => {
        try {
            await deleteAdmin(admin.id, cascade);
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
            <AdminEditPanel
                admin={admin}
                position={position}
                onClose={handleCloseAll}
                onSaved={() => {
                    onUpdated && onUpdated();
                    handleCloseAll();
                }}
            />
        );
    }

    if (!admin) return null;

    return (
        <div className="entity-overlay" onClick={onClose}>
            <div className="entity-panel" onClick={e => e.stopPropagation()}>
                <div className="entity-header">
                    <h2 className="entity-title">
                        {admin.surname} {admin.name} {admin.middle_name}
                    </h2>
                    <button className="entity-close" onClick={onClose}>×</button>
                </div>

                <div className="entity-description">
                    <strong>Логин:</strong> {admin.login}
                </div>

                <div className="entity-description">
                    <strong>Должность:</strong>{' '}
                    {position || <span className="entity-empty">Не указана</span>}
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

                {/* {!readOnly && confirmDelete && (
                    <div className="entity-confirm">
                        <p>Удалить администратора?</p>
                        <div className="entity-confirm-buttons">
                            <button onClick={() => handleDelete('yes')} className="confirm-yes">
                                Да
                            </button>
                            <button onClick={() => setConfirmDelete(false)} className="confirm-no">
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
                    <div className="entity-error">{error}</div>
                )}
            </div>
        </div>
    );
}
