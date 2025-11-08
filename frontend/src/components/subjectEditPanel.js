import { useState } from 'react';
import { createSubject, updateSubject } from '../api/subjects';
import '../components-styles/facultyPanel.css';

export default function SubjectEditPanel({ item, onClose, onSaved }) {
    const isNew = !item;
    const [name, setName] = useState(item?.name || '');
    const [description, setDescription] = useState(item?.description || '');
    const [error, setError] = useState(null);

    const handleSave = async (e) => {
        e.preventDefault();
        try {
            const payload = { name, description };
            if (isNew) await createSubject(payload);
            else await updateSubject(item.id, payload);
            onSaved();
        } catch (err) {
            console.error('Ошибка при сохранении предмета:', err.message);
            setError('Не удалось сохранить предмет');
        }
    };

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>
                <h3>{isNew ? 'Добавление предмета' : 'Редактирование предмета'}</h3>

                <form onSubmit={handleSave} className="faculty-form">
                    <label>Название предмета:</label>
                    <input
                        type="text"
                        value={name}
                        onChange={(e) => setName(e.target.value)}
                        required
                    />

                    <label>Описание:</label>
                    <textarea
                        value={description}
                        onChange={(e) => setDescription(e.target.value)}
                        rows="4"
                    />

                    <div className="faculty-actions">
                        <button type="submit" className="faculty-save">Сохранить</button>
                        <button
                            type="button"
                            className="faculty-cancel"
                            onClick={onClose}
                        >
                            Отмена
                        </button>
                    </div>
                </form>

                {error && <div className="faculty-error">{error}</div>}
            </div>
        </div>
    );
}
