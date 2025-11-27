import { useState } from 'react';
import { resetUserPassword } from '../api/users';
import ErrorMessage from '../components/errorMessage';

import { LimitedInput } from '../components/limitedInput';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';

export default function UserProfileEditPanel({ profile, onSave, onClose, isNew }) {
    const [surname, setSurname] = useState(profile?.surname || '');
    const [name, setName] = useState(profile?.name || '');
    const [middleName, setMiddleName] = useState(profile?.middle_name || '');
    const [login, setLogin] = useState(profile?.login || '');
    const [password, setPassword] = useState('');
    const [passwordStatus, setPasswordStatus] = useState(profile?.password_status || null);

    const [error, setError] = useState(null);
    const [info, setInfo] = useState(null);

    const validatePassword = (pwd) => {
        return (
            pwd.length >= 8 &&
            /[A-Za-zА-Яа-я]/.test(pwd) &&
            /\d/.test(pwd) &&
            /[!@_$=+-]/.test(pwd)
        );
    };

    const handleSave = (e) => {
        e.preventDefault();
        setError(null);

        const updated = {
            surname,
            name,
            middle_name: middleName,
            login,
        };

        if (isNew) {
            if (!password.trim()) {
                setError('Введите пароль');
                return;
            }

            if (!validatePassword(password)) {
                setError(
                    'Требования к паролю:\n' +
                    ' - минимум 8 символов;\n' +
                    ' - содержит буквы (A-Z/А-Я);\n' +
                    ' - содержит цифры;\n' +
                    ' - содержит спецсимволы (!@_$=+-).'
                );
                return;
            }

            updated.password = password;
        }

        onSave(updated);
    };

    const handleResetPassword = async () => {
        try {
            await resetUserPassword(profile.id);
            setInfo(
                'Пароль успешно сброшен. Пользователь должен сменить его при следующем входе.'
            );
            setPasswordStatus('reset');
        } catch (err) {
            setError('Не удалось сбросить пароль');
        }
    };

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div className="entity-panel" onClick={(e) => e.stopPropagation()}>
                    <div className="entity-header">
                        <h2 className="entity-title">
                            {isNew ? 'Новый профиль' : 'Редактирование профиля'}
                        </h2>
                        <button className="entity-close" onClick={onClose}>×</button>
                    </div>

{/* 
                    <button className="entity-close" onClick={onClose}>×</button>

                    <h3 className="entity-title">
                        
                    </h3> */}

                    <form onSubmit={handleSave} className="entity-form">

                        <label className="entity-label">Фамилия:</label>
                        <LimitedInput
                            value={surname}
                            onChange={(e) => setSurname(e.target.value)}
                            maxLength={50}
                            placeholder="Фамилия"
                        />

                        <label className="entity-label">Имя:</label>
                        <LimitedInput
                            value={name}
                            onChange={(e) => setName(e.target.value)}
                            maxLength={50}
                            placeholder="Имя"
                        />

                        <label className="entity-label">Отчество:</label>
                        <LimitedInput
                            value={middleName}
                            onChange={(e) => setMiddleName(e.target.value)}
                            maxLength={50}
                            placeholder="Отчество"
                        />

                        <label className="entity-label">Логин:</label>
                        <LimitedInput
                            value={login}
                            onChange={(e) => setLogin(e.target.value)}
                            maxLength={50}
                            placeholder="Логин"
                        />

                        {isNew && (
                            <>
                                <label className="entity-label">Пароль:</label>
                                <LimitedInput
                                    value={password}
                                    type={"password"}
                                    onChange={(e) => setPassword(e.target.value)}
                                    maxLength={50}
                                    placeholder="Пароль"
                                />
                            </>
                        )}

                        <div className="entity-actions">
                            <button type="submit" className="entity-save">
                                Сохранить
                            </button>

                            {!isNew && passwordStatus === 'set_user' && (
                                <button
                                    type="button"
                                    className="entity-edit"
                                    onClick={handleResetPassword}
                                >
                                    Сбросить пароль
                                </button>
                            )}
                        </div>
                    </form>

                    {info && <div className="entity-confirm">{info}</div>}

                    {error && (
                        <div className="entity-error-banner">
                            {error}
                        </div>
                    )}
                </div>
            </div>
        </>
    );
}
