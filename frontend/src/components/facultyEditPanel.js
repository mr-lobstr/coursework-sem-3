import { useState } from 'react';
import { updateFaculty, createFaculty } from '../api/faculties';
import '../components-styles/facultyPanel.css';

export default function FacultyEditPanel({ faculty, onClose, onSaved }) {
    const isEdit = !!faculty; // true — редактирование, false — создание
    const [name, setName] = useState(faculty?.name || '');
    const [description, setDescription] = useState(faculty?.description || '');
    const [error, setError] = useState(null);

    const handleSave = async e => {
        e.preventDefault();
        try {
            if (isEdit) {
                await updateFaculty(faculty.id, { name, description });
            } else {
                await createFaculty({ name, description });
            }
            onSaved && onSaved();
        } catch (err) {
            setError(err.message);
        }
    };

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={e => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>
                <h3>{isEdit ? 'Редактирование факультета' : 'Добавление факультета'}</h3>

                <form onSubmit={handleSave} className="faculty-form">
                    <label className="faculty-label" htmlFor="faculty-name">
                        Название факультета:
                    </label>
                    <input
                        id="faculty-name"
                        type="text"
                        placeholder="Введите название..."
                        value={name}
                        onChange={e => setName(e.target.value)}
                        required
                    />

                    <label className="faculty-label" htmlFor="faculty-description">
                        Описание факультета:
                    </label>
                    <textarea
                        id="faculty-description"
                        placeholder="Введите описание..."
                        value={description}
                        onChange={e => setDescription(e.target.value)}
                        rows="4"
                    ></textarea>

                    <div className="faculty-actions">
                        <button type="submit" className="faculty-save">
                            {isEdit ? 'Сохранить' : 'Добавить'}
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
