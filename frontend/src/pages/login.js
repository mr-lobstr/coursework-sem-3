import { useState } from 'react';
import { useNavigate } from 'react-router-dom';
import { useAuth } from '../context/auth';
import ErrorMessage from '../components/errorMessage';

import '../pages-styles/login.css';

export default function Login() {
    const [login_, setLogin] = useState('');
    const [password, setPassword] = useState('');
    const { login, error, setError } = useAuth();

    const navigate = useNavigate();

    const handleSubmit = async (e) => {
        e.preventDefault();

        const success = await login(login_, password);

        if (success) {
            navigate('/');
        }
    };

    return (
        <div className="login-container">
            <div className="login-panel">
                <h2 className="login-title">Вход</h2>

                <form className="login-form" onSubmit={handleSubmit}>
                    <input
                        type="text"
                        name="login"
                        autoComplete="username"
                        placeholder="Логин"
                        className="login-input"
                        value={login_}
                        onChange={e => setLogin(e.target.value)}
                        required
                    />

                    <input
                        type="password"
                        name="password"
                        autoComplete="current-password"
                        placeholder="Пароль"
                        className="login-input"
                        value={password}
                        onChange={e => setPassword(e.target.value)}
                        required
                    />

                    <button type="submit" className="login-button">
                        Войти
                    </button>
                </form>

                {error && (
                    <ErrorMessage
                        message={error}
                        onClose={() => setError(null)}
                    />
                )}
            </div>
        </div>
    );
}
