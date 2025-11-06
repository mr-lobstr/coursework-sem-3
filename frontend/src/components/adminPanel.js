import { useEffect, useState } from 'react';
import { useAuth } from '../context/AuthContext';
import { deleteAdmin, getAdminDataById } from '../api/admins';
import AdminEditPanel from './adminEditPanel';
import '../components-styles/facultyPanel.css';

export default function AdminPanel({ item, onClose, onUpdated, readOnly = false }) {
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

    // Закрытие обеих панелей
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
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>

                <div className="faculty-title">
                    {admin.surname} {admin.name} {admin.middle_name}
                </div>

                <div className="faculty-description">
                    <strong>Логин:</strong> {admin.login}
                </div>

                <div className="faculty-description">
                    <strong>Должность:</strong>{' '}
                    {position || <span className="faculty-empty">Не указана</span>}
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

                {!readOnly && confirmDelete && (
                    <div className="faculty-confirm">
                        <p>Удалить администратора?</p>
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

                {error && !confirmDelete && <div className="faculty-error">{error}</div>}
            </div>
        </div>
    );
}
