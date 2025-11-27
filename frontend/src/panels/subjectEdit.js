import { useState } from 'react';
import { createSubject, updateSubject } from '../api/subjects';
import ErrorMessage from '../components/errorMessage';
import { LimitedInput, LimitedTextarea } from '../components/limitedInput';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';

export default function SubjectEditPanel({ item, onClose, onSaved }) {
    const isNew = !item;
    const [name, setName] = useState(item?.name || '');
    const [description, setDescription] = useState(item?.description || '');
    const [error, setError] = useState(null);

    const handleSave = async (e) => {
        e.preventDefault();
        setError(null);

        try {
            const payload = { name, description };

            if (isNew) await createSubject(payload);
            else await updateSubject(item.id, payload);

            onSaved();
        } catch (err) {
            setError('Не удалось сохранить предмет');
        }
    };

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div className="entity-panel subject-panel" onClick={(e) => e.stopPropagation()}>
                    <div className="entity-header">
                        <h2 className="entity-title">
                        {isNew ? 'Добавление предмета' : 'Редактирование предмета'}
                        </h2>
                        <button
                            className="entity-close"
                            onClick={onClose}
                        >
                            ×
                        </button>
                    </div>

                    <form onSubmit={handleSave} className="entity-form">

                        <label className="entity-label">Название предмета:</label>
                        <LimitedTextarea
                            value={name}
                            onChange={(e) => setName(e.target.value)}
                            maxLength={200}
                            placeholder="Название предмета"
                        />

                        <label className="entity-label">Описание:</label>
                        <LimitedTextarea
                            value={description}
                            onChange={(e) => setDescription(e.target.value)}
                            placeholder="Описание (необязательно)"
                        />

                        <div className="entity-actions">
                            <button type="submit" className="entity-save">
                                Сохранить
                            </button>

                            <button
                                type="button"
                                className="entity-cancel"
                                onClick={onClose}
                            >
                                Отмена
                            </button>
                        </div>
                    </form>
                </div>
            </div>

            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}
        </>
    );
}
