import { useState } from 'react';
import { useAuth } from '../context/auth';
import { deleteSubject } from '../api/subjects';
import SubjectEditPanel from './subjectEdit';
import ErrorMessage from '../components/errorMessage';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityView.css';

export default function SubjectViewPanel({ item, onClose, onUpdated, readOnly = false }) {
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
        <div className="entity-overlay" onClick={onClose}>
            <div className="entity-panel subject-panel" onClick={e => e.stopPropagation()}>
                
                {/* <button className="entity-close" onClick={onClose}>×</button>

                <div className="entity-title">{subject.name}</div> */}

                <div className="entity-header">
                    <h2 className="entity-title">
                        {subject.name}
                    </h2>
                    <button
                        className="entity-close"
                        onClick={onClose}
                    >
                        ×
                    </button>
                </div>

                {subject.description ? (
                    <div className="entity-description">
                        {subject.description}
                    </div>
                ) : (
                    <div className="entity-description entity-empty">
                        Описание отсутствует
                    </div>
                )}

                {!readOnly && user?.role_id && (
                    <div className="entity-actions">
                        <button
                            className="entity-edit"
                            onClick={() => setShowEdit(true)}
                        >
                            Редактировать
                        </button>
                        <button
                            className="entity-delete"
                            onClick={() => handleDelete('no')}
                        >
                            Удалить
                        </button>
                    </div>
                )}

                {confirmDelete && (
                    <div className="entity-confirm">
                        <p>Существуют связанные данные. Всё равно удалить?</p>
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

                {error && !confirmDelete && (
                    <ErrorMessage
                        message={error}
                        onClose={() => setError(null)}
                    />
                )}
            </div>
        </div>
    );
}
