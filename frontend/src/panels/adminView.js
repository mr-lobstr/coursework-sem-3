import { useEffect, useState } from 'react';
import { useAuth } from '../context/auth';
import { deleteAdmin, getAdminDataById } from '../api/admins';
import AdminEditPanel from '../panels/adminEdit';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityView.css';


export default function AdminViewPanel({ item, onClose, onUpdated, readOnly = false }) {
    const admin = item;
    const { user } = useAuth();
    const [showEdit, setShowEdit] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);
    const [error, setError] = useState(null);
    const [position, setPosition] = useState('');

    // Подгрузка admin_data
    useEffect(() => {
        const loadAdminData = async () => {
            try {
                const data = await getAdminDataById(admin.id);
                setPosition(data.position);
            } catch (err) {
                console.error('Ошибка загрузки admin_data:', err.message);
            }
        };
        loadAdminData();
    }, [admin]);

    // Удаление
    const handleDelete = async (cascade = 'no') => {
        try {
            await deleteAdmin(admin.id, cascade);
            onUpdated && onUpdated();
            onClose();
        } catch (err) {
            console.error('Ошибка удаления администратора:', err.message);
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
                    <button
                        className="entity-close"
                        onClick={onClose}
                    >
                        ×
                    </button>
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

                {!readOnly && confirmDelete && (
                    <div className="entity-confirm">
                        <p>Удалить администратора?</p>
                        <div className="entity-confirm-buttons">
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

                {error && !confirmDelete && <div className="entity-error">{error}</div>}
            </div>
        </div>
    );
}
