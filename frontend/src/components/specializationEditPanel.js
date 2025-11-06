import { useState } from 'react';
import { updateSpecialization, createSpecialization } from '../api/specializations';
import '../components-styles/facultyPanel.css';

export default function SpecializationEditPanel({ specialization, onClose, onSaved }) {
    const [code, setCode] = useState(specialization?.code || '');
    const [name, setName] = useState(specialization?.name || '');
    const [description, setDescription] = useState(specialization?.description || '');
    const [error, setError] = useState(null);

    const handleSave = async (e) => {
        e.preventDefault();
        try {
            if (specialization) {
                await updateSpecialization(specialization.id, { code, name, description });
            } else {
                await createSpecialization({ code, name, description });
            }
            onSaved && onSaved();
        } catch (err) {
            setError(err.message);
        }
    };

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>
                <h3>{specialization ? 'Редактирование направления' : 'Добавление направления'}</h3>

                <form onSubmit={handleSave} className="faculty-form">
                    <label>Код направления</label>
                    <input
                        type="text"
                        placeholder="Например, 09.03.01"
                        value={code}
                        onChange={(e) => setCode(e.target.value)}
                        required
                    />

                    <label>Название направления</label>
                    <input
                        type="text"
                        placeholder="Название направления"
                        value={name}
                        onChange={(e) => setName(e.target.value)}
                        required
                    />

                    <label>Описание</label>
                    <textarea
                        placeholder="Описание направления"
                        value={description}
                        onChange={(e) => setDescription(e.target.value)}
                        rows="4"
                        style={{ resize: 'vertical' }}
                    ></textarea>

                    <div className="faculty-actions">
                        <button type="submit" className="faculty-save">
                            Сохранить
                        </button>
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
