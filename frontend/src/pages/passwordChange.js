import { useState } from 'react';
import { useNavigate } from 'react-router-dom';
import { useAuth } from '../context/auth';
import { changePassword } from '../api/users';
import ErrorMessage from '../components/errorMessage';

import '../pages-styles/passwordChange.css';

export default function PasswordChange() {
    const [password1, setPassword1] = useState('');
    const [password2, setPassword2] = useState('');
    const [error, setError] = useState(null);

    const { user, setUser } = useAuth();
    const navigate = useNavigate();

    const old_status = user.password_status;

    const validatePassword = (pwd) => {
        return (
            pwd.length >= 8 &&
            /[A-Za-zА-Яа-я]/.test(pwd) &&
            /\d/.test(pwd) &&
            /[!@_$=+-]/.test(pwd)
        );
    };

    const handleSubmit = async e => {
        e.preventDefault();
        if (password1 !== password2) {
            setError('Пароли не совпадают');
            return;
        }

        if (!validatePassword(password1)) {
            setError(
                'Требования к паролю:\n' +
                ' - минимум 8 символов;\n' +
                ' - содержит буквы (A-Z/А-Я);\n' +
                ' - содержит цифры;\n' +
                ' - содержит спецсимволы (!@_$=+-).'
            );
            return;
        }

        try {
            await changePassword(user.id, { password: password1 });

            const updatedUser = { ...user, password_status: 'set_user' };
            localStorage.setItem('user', JSON.stringify(updatedUser));
            setUser(updatedUser);

            if (old_status !== 'set_user') {
                navigate("/");
            } else {
                navigate(-1);
            }
        } catch (err) {
            setError(err.message || 'Ошибка изменения пароля');
        }
    };

    return (
        <div className="password-container">
            <div className="password-panel">
                <h2 className="password-title">Смена пароля</h2>
                <form className="password-form" onSubmit={handleSubmit}>
                    <input
                        type="password"
                        name="newPassword"
                        autoComplete="new-password"
                        placeholder="Новый пароль"
                        className="password-input"
                        value={password1}
                        onChange={e => setPassword1(e.target.value)}
                        required
                    />
                    <input
                        type="password"
                        name="repeatPassword"
                        autoComplete="new-password"
                        placeholder="Повторите пароль"
                        className="password-input"
                        value={password2}
                        onChange={e => setPassword2(e.target.value)}
                        required
                    />
                    <button type="submit" className="password-button">
                        Изменить пароль
                    </button>
                </form>

                {error && (
                    <ErrorMessage message={error} onClose={() => setError(null)} />
                )}
            </div>
        </div>
    );
}
