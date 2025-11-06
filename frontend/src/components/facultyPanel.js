import { useState } from 'react';
import { useAuth } from '../context/AuthContext';
import { deleteFaculty } from '../api/faculties';
import FacultyEditPanel from './facultyEditPanel';
import '../components-styles/facultyPanel.css';

export default function FacultyPanel({ item, onClose, onUpdated, readOnly = false }) {
    const faculty = item;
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
            if (!readOnly) {
                setError(err.message);
                setConfirmDelete(true);
            }
        }
    };

    const handleCloseAll = () => {
        setShowEdit(false);
        onClose();
    };

    if (showEdit) {
        return (
            <FacultyEditPanel
                faculty={faculty}
                onClose={handleCloseAll}
                onSaved={() => {
                    onUpdated && onUpdated();
                    handleCloseAll();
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

                {/* Кнопки действий только если НЕ readOnly */}
                {!readOnly && user?.role_id && (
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

                {/* Подтверждение и ошибки — тоже скрываем в readOnly */}
                {!readOnly && confirmDelete && (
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

                {!readOnly && error && !confirmDelete && (
                    <div className="faculty-error">{error}</div>
                )}
            </div>
        </div>
    );
}
