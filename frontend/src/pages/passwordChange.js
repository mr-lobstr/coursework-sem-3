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

    const { user } = useAuth();
    const navigate = useNavigate();

    const handleSubmit = async e => {
        e.preventDefault();
        if (password1 !== password2) {
            setError('Пароли не совпадают');
            return;
        }
        try {
            await changePassword(user.id, { password: password1 });
            navigate('/');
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
