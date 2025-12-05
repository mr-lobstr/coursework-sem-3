import { useState } from 'react';
import { useNavigate } from 'react-router-dom';
import { updateGroup, createGroup, deleteGroup } from '../api/groups';
import ErrorMessage from '../components/errorMessage';
import { LimitedInput } from '../components/limitedInput';
import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';
import '../panels-styles/entityView.css';

export function GroupEditPanel({ item, onClose, onSaved }) {
    const isNew = !item;

    const [name, setName] = useState(item?.name || '');
    const [startYear, setStartYear] = useState(item?.start_year || '');
    const [error, setError] = useState(null);

    const handleSave = async e => {
        e.preventDefault();
        setError(null);

        try {
            const payload = {
                name,
                start_year: startYear
            };

            if (isNew) {
                await createGroup(payload);
            } else {
                await updateGroup(item.id, payload);
            }

            onSaved && onSaved();
        } catch {
            setError('Не удалось сохранить группу');
        }
    };

    return (
        <div className="entity-overlay" onClick={onClose}>
            <div className="entity-panel" onClick={e => e.stopPropagation()}>
                <div className="entity-header">
                    <h2 className="entity-title">
                        {isNew ? 'Добавление группы' : 'Редактирование группы'}
                    </h2>
                    <button className="entity-close" onClick={onClose}>×</button>
                </div>

                <form onSubmit={handleSave} className="entity-form">
                    <label className="entity-label">Название:</label>
                    <LimitedInput
                        value={name}
                        onChange={e => setName(e.target.value)}
                        maxLength={50}
                        placeholder="Название"
                    />

                    <label className="entity-label">Год начала обучения:</label>
                    <input
                        type="number"
                        value={startYear}
                        onChange={e => setStartYear(e.target.value)}
                        min="2000"
                        required
                    />

                    <div className="entity-actions">
                        <button type="submit" className="entity-save">Сохранить</button>
                        <button type="button" className="entity-cancel" onClick={onClose}>Отмена</button>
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

export function GroupViewPanel({ item, onClose, onUpdated, readOnly = false }) {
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
                    <h2 className="entity-title">{group.name}</h2>
                    <button className="entity-close" onClick={onClose}>×</button>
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

                {/* {!readOnly && confirmDelete && (
                    <div className="entity-confirm">
                        <p>Есть связанные записи. Всё равно удалить?</p>
                        <div className="entity-confirm-buttons">
                            <button onClick={() => handleDelete('yes')} className="confirm-yes">Да</button>
                            <button onClick={() => setConfirmDelete(false)} className="confirm-no">Нет</button>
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
                    <ErrorMessage
                        message={error}
                        onClose={() => setError(null)}
                    />
                )}
            </div>
        </div>
    );
}
