// src/components/studentEditPanel.js
import { useState, useEffect } from 'react';
import { createStudent, updateStudent, getStudentDataById } from '../api/students';
import { getGroups, getGroupById } from '../api/groups';
import EntityPickerPanel from './entityPickerPanel';
import { Edit3 } from 'lucide-react';
import '../components-styles/facultyPanel.css';

export default function StudentEditPanel({ item, onClose, onSaved, defaultGroup }) {
    const isNew = !item;
    const [surname, setSurname] = useState(item?.surname || '');
    const [name, setName] = useState(item?.name || '');
    const [middleName, setMiddleName] = useState(item?.middle_name || '');
    const [login, setLogin] = useState(item?.login || '');
    const [group, setGroup] = useState(item?.group || defaultGroup || null);
    const [enrollmentDate, setEnrollmentDate] = useState(item?.enrollment_date || '');
    const [educationForm, setEducationForm] = useState(item?.education_form || 'очная');
    const [error, setError] = useState(null);
    const [showGroupPicker, setShowGroupPicker] = useState(false);

    // 🔹 Подгрузка student_data и группы
    useEffect(() => {
        if (!isNew && item?.id) {
            const loadStudentData = async () => {
                try {
                    const data = await getStudentDataById(item.id);
                    setEnrollmentDate(data.enrollment_date || '');
                    setEducationForm(data.education_form || 'очная');
                    if (data.group) {
                        setGroup(data.group);
                    } else if (data.group_id) {
                        const g = await getGroupById(data.group_id);
                        setGroup(g);
                    }
                } catch (err) {
                    console.error('Ошибка загрузки данных студента:', err.message);
                }
            };
            loadStudentData();
        }
    }, [item, isNew]);

    const handleSave = async (e) => {
        e.preventDefault();
        try {
            const data = {
                surname,
                name,
                middle_name: middleName,
                login,
                group_id: group?.id,
                enrollment_date: enrollmentDate,
                education_form: educationForm,
                role_id: 3, // студент
            };
            if (isNew) await createStudent(data);
            else await updateStudent(item.id, data);
            onSaved();
        } catch (err) {
            console.error('Ошибка при сохранении студента:', err.message);
            setError('Не удалось сохранить данные студента');
        }
    };

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>
                <h3>{isNew ? 'Добавление студента' : 'Редактирование студента'}</h3>

                <form onSubmit={handleSave} className="faculty-form">
                    <label>Фамилия:</label>
                    <input
                        value={surname}
                        onChange={(e) => setSurname(e.target.value)}
                        required
                    />

                    <label>Имя:</label>
                    <input
                        value={name}
                        onChange={(e) => setName(e.target.value)}
                        required
                    />

                    <label>Отчество:</label>
                    <input
                        value={middleName}
                        onChange={(e) => setMiddleName(e.target.value)}
                    />

                    <label>Логин:</label>
                    <input
                        value={login}
                        onChange={(e) => setLogin(e.target.value)}
                        required
                    />

                    <label>Группа:</label>
                    <div className="input-with-button">
                        <input
                            type="text"
                            value={group?.name || 'Неназначена'}
                            readOnly
                        />
                        <button
                            type="button"
                            className="edit-small-btn"
                            onClick={() => setShowGroupPicker(true)}
                            title="Выбрать группу"
                        >
                            <Edit3 size={16} />
                        </button>
                    </div>

                    <label>Дата поступления:</label>
                    <input
                        type="date"
                        value={enrollmentDate}
                        onChange={(e) => setEnrollmentDate(e.target.value)}
                        required
                    />

                    <label>Форма обучения:</label>
                    <select
                        value={educationForm}
                        onChange={(e) => setEducationForm(e.target.value)}
                    >
                        <option value="очная">Очная</option>
                        <option value="заочная">Заочная</option>
                        <option value="очно-заочная">Очно-заочная</option>
                    </select>

                    <div className="faculty-actions">
                        <button type="submit" className="faculty-save">Сохранить</button>
                        <button type="button" className="faculty-cancel" onClick={onClose}>
                            Отмена
                        </button>
                    </div>
                </form>

                {error && <div className="faculty-error">{error}</div>}
            </div>

            {showGroupPicker && (
                <EntityPickerPanel
                    title="Выберите группу"
                    fetchItems={getGroups}
                    item={(g) => g.name}
                    onSelect={(g) => setGroup(g)}
                    onClose={() => setShowGroupPicker(false)}
                />
            )}
        </div>
    );
}
