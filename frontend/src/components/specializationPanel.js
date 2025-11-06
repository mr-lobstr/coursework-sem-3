import { useState } from 'react';
import { useAuth } from '../context/AuthContext';
import { deleteSpecialization } from '../api/specializations';
import SpecializationEditPanel from './specializationEditPanel';
import '../components-styles/facultyPanel.css';

export default function SpecializationPanel({ item, onClose, onUpdated, readOnly = false }) {
    const specialization = item;
    const { user } = useAuth();
    const [showEdit, setShowEdit] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);
    const [error, setError] = useState(null);

    const handleDelete = async (cascade = 'no') => {
        try {
            await deleteSpecialization(specialization.id, cascade);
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
            <SpecializationEditPanel
                specialization={specialization}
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
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>

                {/* Заголовок — название направления */}
                <div className="faculty-title">{specialization.name}</div>

                <div className="faculty-description">
                    <strong>Код направления:</strong>
                    <div>{specialization.code || <em>Не указано</em>}</div>
                </div>

                <div className="faculty-description">
                    <strong>Описание:</strong>
                    <div>
                        {specialization.description || <em>Описание отсутствует</em>}
                    </div>
                </div>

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

                {/* Подтверждение и ошибки — скрываем в readOnly */}
                {!readOnly && confirmDelete && (
                    <div className="faculty-confirm">
                        <p>Существуют связанные группы. Всё равно удалить?</p>
                        <div className="faculty-confirm-buttons">
                            <button onClick={() => handleDelete('yes')} className="confirm-yes">Да</button>
                            <button onClick={() => setConfirmDelete(false)} className="confirm-no">Нет</button>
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
