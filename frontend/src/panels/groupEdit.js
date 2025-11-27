import { useState } from 'react';
import { updateGroup, createGroup } from '../api/groups';

import ErrorMessage from '../components/errorMessage';
import { LimitedInput } from '../components/limitedInput';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';

export default function GroupEditPanel({ item, onClose, onSaved }) {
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
        } catch (err) {
            console.error('Ошибка при сохранении группы:', err.message);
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
                    <button
                        className="entity-close"
                        onClick={onClose}
                    >
                        ×
                    </button>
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
