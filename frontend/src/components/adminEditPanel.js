import { useState, useEffect } from 'react';
import { createAdmin, updateAdmin, getAdminDataById } from '../api/admins';
import { resetUserPassword } from '../api/user';
import '../components-styles/facultyPanel.css';

export default function AdminEditPanel({ admin, position: initialPosition, onClose, onSaved }) {
    const isNew = !admin;
    const [surname, setSurname] = useState(admin?.surname || '');
    const [name, setName] = useState(admin?.name || '');
    const [middleName, setMiddleName] = useState(admin?.middle_name || '');
    const [login, setLogin] = useState(admin?.login || '');
    const [position, setPosition] = useState(initialPosition || '');
    const [password, setPassword] = useState('');
    const [error, setError] = useState(null);
    const [info, setInfo] = useState(null); // 💬 для сообщений об успехе
    const [passwordStatus, setPasswordStatus] = useState(admin?.password_status || null);

    // Подгрузка должности
    useEffect(() => {
        if (!isNew && !initialPosition) {
            const loadAdminData = async () => {
                try {
                    const data = await getAdminDataById(admin.id);
                    setPosition(data.position || '');
                } catch (err) {
                    console.error('Ошибка подгрузки должности:', err.message);
                }
            };
            loadAdminData();
        }
    }, [admin, isNew, initialPosition]);

    // Сохранение
    const handleSave = async (e) => {
        e.preventDefault();
        try {
            const payload = {
                surname,
                name,
                middle_name: middleName,
                login,
                role_id: admin?.role_id || 1,
                position,
            };

            if (isNew || passwordStatus === 'set_admin') {
                if (!password.trim()) {
                    setError('Введите пароль');
                    return;
                }
                payload.password = password;
            }

            if (isNew) await createAdmin(payload);
            else await updateAdmin(admin.id, payload);

            onSaved();
        } catch (err) {
            console.error('Ошибка сохранения администратора:', err.message);
            setError('Не удалось сохранить администратора');
        }
    };

    // 🔄 Сброс пароля
    const handleResetPassword = async () => {
        try {
            await resetUserPassword(admin.id);
            setInfo('Пароль успешно сброшен. Пользователь должен сменить его при следующем входе.');
            setPasswordStatus('set_admin'); // теперь можно задать новый
        } catch (err) {
            setError('Не удалось сбросить пароль');
        }
    };

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>
                <h3>{isNew ? 'Добавление администратора' : 'Редактирование администратора'}</h3>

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

                    <label>Должность:</label>
                    <input
                        type="text"
                        value={position}
                        onChange={(e) => setPosition(e.target.value)}
                        required
                    />

                    {/* ✅ Условное поле пароля */}
                    {(isNew || passwordStatus === 'set_admin') && (
                        <>
                            <label>{isNew ? 'Пароль:' : 'Новый пароль:'}</label>
                            <input
                                type="password"
                                value={password}
                                onChange={(e) => setPassword(e.target.value)}
                                placeholder="Введите пароль"
                                required={isNew}
                            />
                        </>
                    )}

                    {/* ✅ Кнопка сброса пароля */}
                    {!isNew && passwordStatus === 'set_user' && (
                        <button
                            type="button"
                            className="faculty-delete"
                            style={{ alignSelf: 'flex-start', marginTop: '6px' }}
                            onClick={handleResetPassword}
                        >
                            Сбросить пароль
                        </button>
                    )}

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
                {info && <div className="faculty-confirm">{info}</div>}
            </div>
        </div>
    );
}
