import { useState } from 'react';
import { useAuth } from '../context/AuthContext';
import { deleteFaculty } from '../api/faculties';
import FacultyEditPanel from './facultyEditPanel';
import '../components-styles/facultyPanel.css';

export default function FacultyPanel({ item, onClose, onUpdated }) {
    const faculty = item; // теперь получаем из универсального пропа
    const { user } = useAuth();
    const [showEdit, setShowEdit] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);
    const [error, setError] = useState(null);

    const handleDelete = async (cascade = 'no') => {
        try {
            await deleteFaculty(faculty.id, cascade);
            onUpdated && onUpdated();
            onClose();
        } catch (err) {
            setError(err.message);
            setConfirmDelete(true);
        }
    };

    // 👇 функция, которая закрывает обе панели
    const handleCloseAll = () => {
        setShowEdit(false);
        onClose();
    };

    if (showEdit) {
        return (
            <FacultyEditPanel
                faculty={faculty}
                onClose={handleCloseAll} // закрываем обе панели при отмене
                onSaved={() => {
                    onUpdated && onUpdated(); // обновляем список
                    handleCloseAll();          // и закрываем обе панели
                }}
            />
        );
    }

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={e => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>

                <div className="faculty-title">{faculty.name}</div>

                {faculty.description ? (
                    <div className="faculty-description">{faculty.description}</div>
                ) : (
                    <div className="faculty-description faculty-empty">
                        Описание отсутствует
                    </div>
                )}

                {user?.role_id && (
                    <div className="faculty-actions">
                        <button
                            className="faculty-edit"
                            onClick={() => setShowEdit(true)}
                        >
                            Редактировать
                        </button>
                        <button
                            className="faculty-delete"
                            onClick={() => handleDelete('no')}
                        >
                            Удалить
                        </button>
                    </div>
                )}

                {confirmDelete && (
                    <div className="faculty-confirm">
                        <p>Существуют связанные группы. Всё равно удалить?</p>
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
        </div>
    );
}
