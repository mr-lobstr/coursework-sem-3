import { useState } from 'react';
import { useAuth } from '../context/AuthContext';
import { deleteSubject } from '../api/subjects';
import SubjectEditPanel from './subjectEditPanel';
import '../components-styles/facultyPanel.css';

export default function SubjectPanel({ item, onClose, onUpdated, readOnly = false }) {
    const subject = item;
    const { user } = useAuth();
    const [showEdit, setShowEdit] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);
    const [error, setError] = useState(null);

    const handleDelete = async (cascade = 'no') => {
        try {
            await deleteSubject(subject.id, cascade);
            onUpdated && onUpdated();
            onClose();
        } catch (err) {
            setError(err.message);
            setConfirmDelete(true);
        }
    };

    // закрыть обе панели
    const handleCloseAll = () => {
        setShowEdit(false);
        onClose();
    };

    if (showEdit) {
        return (
            <SubjectEditPanel
                item={subject}
                onClose={handleCloseAll}
                onSaved={() => {
                    onUpdated && onUpdated();
                    handleCloseAll();
                }}
            />
        );
    }

    if (!subject) return null;

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>

                <div className="faculty-title">{subject.name}</div>

                {subject.description ? (
                    <div className="faculty-description">{subject.description}</div>
                ) : (
                    <div className="faculty-description faculty-empty">
                        Описание отсутствует
                    </div>
                )}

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

                {confirmDelete && (
                    <div className="faculty-confirm">
                        <p>Существуют связанные данные. Всё равно удалить?</p>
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
