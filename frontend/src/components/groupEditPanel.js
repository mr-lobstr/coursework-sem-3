import { useState, useEffect } from 'react';
import { updateGroup, createGroup } from '../api/groups';
import { getFaculties, getFacultyById } from '../api/faculties';
import { getSpecializations, getSpecializationById } from '../api/specializations';
import { Edit3 } from 'lucide-react';
import EntityPickerPanel from './entityPickerPanel';
import '../components-styles/facultyPanel.css';

export default function GroupEditPanel({ item, onClose, onSaved, defaultGroup }) {
    const isNew = !item;
    const [name, setName] = useState(item?.name || '');
    const [educationLevel, setEducationLevel] = useState(item?.education_level || 'bachelor');
    const [startYear, setStartYear] = useState(item?.start_year || '');
    const [faculty, setFaculty] = useState(null);
    const [specialization, setSpecialization] = useState(null);
    const [error, setError] = useState(null);

    const [showFacultyPicker, setShowFacultyPicker] = useState(false);
    const [showSpecPicker, setShowSpecPicker] = useState(false);

    // Загружаем текущие факультет и направление, если известны их id
    useEffect(() => {
        const loadRelated = async () => {
            try {
                if (item?.faculty_id) {
                    const f = await getFacultyById(item.faculty_id);
                    setFaculty(f);
                }
                if (item?.specialization_id) {
                    const s = await getSpecializationById(item.specialization_id);
                    setSpecialization(s);
                }
            } catch (err) {
                console.error('Ошибка загрузки связанных данных:', err.message);
            }
        };
        if (!isNew) loadRelated();
    }, [item, isNew]);

    const handleSave = async (e) => {
        e.preventDefault();
        try {
            const payload = {
                name,
                education_level: educationLevel,
                start_year: startYear,
                faculty_id: faculty?.id,
                specialization_id: specialization?.id,
            };
            if (isNew) await createGroup(payload);
            else await updateGroup(item.id, payload);
            onSaved();
        } catch (err) {
            console.error('Ошибка при сохранении группы:', err.message);
            setError('Не удалось сохранить группу');
        }
    };

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>
                <h3>{isNew ? 'Добавление группы' : 'Редактирование группы'}</h3>

                <form onSubmit={handleSave} className="faculty-form">
                    <label>Название:</label>
                    <input
                        type="text"
                        value={name}
                        onChange={(e) => setName(e.target.value)}
                        required
                    />

                    <label>Факультет:</label>
                    <div className="input-with-button">
                        <input
                            type="text"
                            value={faculty?.name || 'Неназначен'}
                            readOnly
                        />
                        <button
                            type="button"
                            className="edit-small-btn"
                            onClick={() => setShowFacultyPicker(true)}
                            title="Выбрать факультет"
                        >
                            <Edit3 size={16} />
                        </button>
                    </div>

                    <label>Направление:</label>
                    <div className="input-with-button">
                        <input
                            type="text"
                            value={specialization ? `${specialization.code} — ${specialization.name}` : 'Неназначено'}
                            readOnly
                        />
                        <button
                            type="button"
                            className="edit-small-btn"
                            onClick={() => setShowSpecPicker(true)}
                            title="Выбрать направление"
                        >
                            <Edit3 size={16} />
                        </button>
                    </div>

                    <label>Уровень обучения:</label>
                    <select
                        value={educationLevel}
                        onChange={(e) => setEducationLevel(e.target.value)}
                    >
                        <option value="bachelor">Бакалавриат</option>
                        <option value="specialty">Специалитет</option>
                    </select>

                    <label>Год начала:</label>
                    <input
                        type="number"
                        value={startYear}
                        onChange={(e) => setStartYear(e.target.value)}
                        min="2000"
                        required
                    />

                    <div className="faculty-actions">
                        <button type="submit" className="faculty-save">Сохранить</button>
                        <button type="button" className="faculty-cancel" onClick={onClose}>
                            Отмена
                        </button>
                    </div>
                </form>

                {error && <div className="faculty-error">{error}</div>}
            </div>

            {showFacultyPicker && (
                <EntityPickerPanel
                    title="Выберите факультет"
                    fetchItems={getFaculties}
                    item={(f) => f.name}
                    onSelect={(f) => setFaculty(f)}
                    onClose={() => setShowFacultyPicker(false)}
                />
            )}

            {showSpecPicker && (
                <EntityPickerPanel
                    title="Выберите направление"
                    fetchItems={getSpecializations}
                    item={(s) => `${s.code} — ${s.name}`}
                    onSelect={(s) => setSpecialization(s)}
                    onClose={() => setShowSpecPicker(false)}
                />
            )}
        </div>
    );
}
