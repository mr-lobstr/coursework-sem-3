import { useState } from 'react';
import { useNavigate } from 'react-router-dom';
import { deleteGroup } from '../api/groups';

import GroupEditPanel from './groupEdit';
import ErrorMessage from '../components/errorMessage';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityView.css';

export default function GroupViewPanel({ item, onClose, onUpdated, readOnly = false }) {
    const group = item;
    const navigate = useNavigate();

    const [showEdit, setShowEdit] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);
    const [error, setError] = useState(null);

    const handleDelete = async (cascade = 'no') => {
        try {
            await deleteGroup(group.id, cascade);
            onUpdated && onUpdated();
            onClose();
        } catch (err) {
            setError(err.message);
            setConfirmDelete(true);
        }
    };

    if (showEdit) {
        return (
            <GroupEditPanel
                item={group}
                onClose={() => setShowEdit(false)}
                onSaved={() => {
                    onUpdated && onUpdated();
                    onClose();
                }}
            />
        );
    }

    if (!group) return null;

    return (
        <div className="entity-overlay" onClick={onClose}>
            <div className="entity-panel" onClick={e => e.stopPropagation()}>
                <div className="entity-header">
                    <h2 className="entity-title">
                        {group.name}
                    </h2>
                    <button
                        className="entity-close"
                        onClick={onClose}
                    >
                        ×
                    </button>
                </div>

                <div className="entity-description">
                    <strong>Год начала обучения:</strong> {group.start_year}
                </div>

                <button
                    className="entity-edit"
                    onClick={() => navigate(`/admin-page/students/${group.id}`)}
                    style={{ marginTop: '8px' }}
                >
                    Список студентов
                </button>

                {!readOnly && (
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
                        <p>Есть связанные записи. Всё равно удалить?</p>
                        <div className="entity-confirm-buttons">
                            <button onClick={() => handleDelete('yes')} className="confirm-yes">
                                Да
                            </button>
                            <button onClick={() => setConfirmDelete(false)} className="confirm-no">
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
