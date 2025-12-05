import { useEffect, useState } from 'react';
import { useAuth } from '../context/auth';
import { useNavigate } from 'react-router-dom';
import { getRoles, resetUserPassword } from '../api/users';
import { LimitedInput } from '../components/limitedInput';
import ErrorMessage from '../components/errorMessage'

import '../panels-styles/profile.css';
import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';

export function ProfilePanel({ onClose }) {
    const { user, setError } = useAuth();
    const navigate = useNavigate();
    const [roleLabel, setRoleLabel] = useState('');

    useEffect(() => {
        const loadRole = async () => {
            try {
                const roles = await getRoles();
                const found = roles.find(r => r.id === user.role_id);
                if (!found) return;
                const map = {
                    admin: 'Администратор',
                    teacher: 'Преподаватель',
                    student: 'Студент'
                };
                const translated = map[found.name] || found.name;
                setRoleLabel(translated);
            } catch (e) {
                setError(e.message || 'Ошибка получения роли');
            }
        };

        if (user) loadRole();
    }, [user, setError]);

    if (!user) return null;

    const handleCopyLogin = () => {
        navigator.clipboard.writeText(user.login);
    };

    const handleChangePassword = () => {
        onClose();
        navigate('/password-change');
    };

    return (
        <div className="profile-overlay" onClick={onClose}>
            <div className="profile-panel" onClick={e => e.stopPropagation()}>
                <button className="profile-close" onClick={onClose}>×</button>

                <div className="profile-content">
                    <div className="profile-name">
                        {user.surname} {user.name} {user.middle_name}
                    </div>

                    {roleLabel && <div className="profile-role">{roleLabel}</div>}

                    <div className="profile-bottom">
                        <div
                            className="profile-login"
                            onClick={handleCopyLogin}
                            title="Нажмите, чтобы скопировать логин"
                        >
                            {user.login}
                        </div>

                        <button
                            className="profile-password"
                            onClick={handleChangePassword}
                        >
                            Сменить пароль
                        </button>
                    </div>
                </div>
            </div>
        </div>
    );    
}

export function UserProfileEditPanel({ profile, onSave, onClose, isNew }) {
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
            /[A-Za-z]/.test(pwd) &&
            /\d/.test(pwd) &&
            /[!@_$=+-]/.test(pwd)
        );
    };

    const validateLogin = (pwd) => {
        return /^[A-Za-z0-9!@_$=+\-]+$/.test(login);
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

            if (!validateLogin(login)) {
                setError(
                    'Логин может содержать только следующие символы:\n' +
                    ' - латинские буквы (A-Z/a-z);\n' +
                    ' - цифры;\n' +
                    ' - спецсимволы (!@_$=+-).'
                );
                return;
            }

            if (!validatePassword(password)) {
                setError(
                    'Требования к паролю:\n' +
                    ' - минимум 8 символов;\n' +
                    ' - содержит буквы (A-Z/a-z);\n' +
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
            setInfo('Пароль успешно сброшен. Пользователь должен сменить его при следующем входе.');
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

                    {error && <ErrorMessage
                        message={error}
                        onClose={() => setError(null)}
                    />}
                </div>
            </div>
        </>
    );
}
