import { useState, useEffect } from 'react';
import { createTeacher, updateTeacher, getTeacherDataById } from '../api/teachers';
import { resetUserPassword } from '../api/user';
import '../components-styles/facultyPanel.css';

export default function TeacherEditPanel({ teacher, teacherData: initialData, onClose, onSaved }) {
    const isNew = !teacher;

    // Основные поля пользователя
    const [surname, setSurname] = useState(teacher?.surname || '');
    const [name, setName] = useState(teacher?.name || '');
    const [middleName, setMiddleName] = useState(teacher?.middle_name || '');
    const [login, setLogin] = useState(teacher?.login || '');
    const [roleId] = useState(teacher?.role_id || 3);
    const [password, setPassword] = useState('');

    // Данные преподавателя
    const [position, setPosition] = useState(initialData?.position || '');
    const [academicDegree, setAcademicDegree] = useState(initialData?.academic_degree || '');
    const [academicRank, setAcademicRank] = useState(initialData?.academic_rank || '');

    const [error, setError] = useState(null);
    const [success, setSuccess] = useState(null);
    const [canReset, setCanReset] = useState(false);

    // Списки степеней и званий
    const degreeOptions = [
        { value: 'кандидат наук', label: 'Кандидат наук' },
        { value: 'доктор наук', label: 'Доктор наук' },
        { value: 'PhD', label: 'PhD' }
    ];

    const rankOptions = [
        { value: 'доцент', label: 'Доцент' },
        { value: 'профессор', label: 'Профессор' },
        { value: 'старший преподаватель', label: 'Старший преподаватель' },
        { value: 'ассистент', label: 'Ассистент' }
    ];

    useEffect(() => {
        const load = async () => {
            if (teacher && !initialData) {
                try {
                    const data = await getTeacherDataById(teacher.id);
                    setPosition(data.position || '');
                    setAcademicDegree(data.academic_degree || '');
                    setAcademicRank(data.academic_rank || '');
                } catch (err) {
                    console.error('Ошибка при загрузке данных преподавателя:', err.message);
                }
            }
        };
        load();

        if (teacher?.password_status === 'set_user') setCanReset(true);
    }, [teacher, initialData]);

    const handleSave = async (e) => {
        e.preventDefault();
        try {
            const payload = {
                surname,
                name,
                middle_name: middleName,
                login,
                password: password || undefined,
                role_id: roleId,
                position,
                academic_degree: academicDegree,
                academic_rank: academicRank,
            };

            if (isNew) await createTeacher(payload);
            else await updateTeacher(teacher.id, payload);

            onSaved();
        } catch (err) {
            console.error('Ошибка при сохранении преподавателя:', err.message);
            setError('Не удалось сохранить преподавателя');
        }
    };

    const handleResetPassword = async () => {
        try {
            await resetUserPassword(teacher.id);
            setSuccess('Пароль успешно сброшен');
            setCanReset(false);
        } catch (err) {
            console.error('Ошибка при сбросе пароля:', err.message);
            setError('Не удалось сбросить пароль');
        }
    };

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>
                    ×
                </button>
                <h3>{isNew ? 'Добавление преподавателя' : 'Редактирование преподавателя'}</h3>

                <form onSubmit={handleSave} className="faculty-form">
                    <label>Фамилия:</label>
                    <input
                        type="text"
                        value={surname}
                        onChange={(e) => setSurname(e.target.value)}
                        required
                    />

                    <label>Имя:</label>
                    <input
                        type="text"
                        value={name}
                        onChange={(e) => setName(e.target.value)}
                        required
                    />

                    <label>Отчество:</label>
                    <input
                        type="text"
                        value={middleName}
                        onChange={(e) => setMiddleName(e.target.value)}
                    />

                    <label>Логин:</label>
                    <input
                        type="text"
                        value={login}
                        onChange={(e) => setLogin(e.target.value)}
                        required
                    />

                    {isNew && (
                        <>
                            <label>Пароль:</label>
                            <input
                                type="password"
                                value={password}
                                onChange={(e) => setPassword(e.target.value)}
                                required
                            />
                        </>
                    )}

                    <label>Должность:</label>
                    <input
                        type="text"
                        value={position}
                        onChange={(e) => setPosition(e.target.value)}
                        required
                    />

                    <label>Учёная степень:</label>
                    <select
                        value={academicDegree}
                        onChange={(e) => setAcademicDegree(e.target.value)}
                    >
                        {degreeOptions.map((opt) => (
                            <option key={opt.value} value={opt.value}>
                                {opt.label}
                            </option>
                        ))}
                    </select>

                    <label>Учёное звание:</label>
                    <select
                        value={academicRank}
                        onChange={(e) => setAcademicRank(e.target.value)}
                    >
                        {rankOptions.map((opt) => (
                            <option key={opt.value} value={opt.value}>
                                {opt.label}
                            </option>
                        ))}
                    </select>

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

                {canReset && (
                    <div style={{ marginTop: '10px' }}>
                        <button
                            className="faculty-delete"
                            onClick={handleResetPassword}
                        >
                            Сбросить пароль
                        </button>
                    </div>
                )}

                {error && <div className="faculty-error">{error}</div>}
                {success && (
                    <div
                        className="faculty-confirm"
                        style={{ color: 'green', borderColor: '#bbf7d0' }}
                    >
                        {success}
                    </div>
                )}
            </div>
        </div>
    );
}
