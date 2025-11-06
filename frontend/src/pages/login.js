import { useState } from 'react';
import { useNavigate } from 'react-router-dom';
import { useAuth } from '../context/AuthContext';

export default function Login() {
    const [login_, setLogin] = useState('');
    const [password, setPassword] = useState('');
    const {login, error } = useAuth();
    const navigate = useNavigate();

    const handleSubmit = async e => {
        e.preventDefault();

        const success = await login(login_, password);

        if (success) {
            const user = JSON.parse(localStorage.getItem('user'));
            if (user.password_status !== 'set_user') {
                navigate('/password-change');
            } else {
                navigate('/');
            }
        }
    };

    return (
        <div>
            <h2>Вход</h2>
            <form onSubmit={handleSubmit}>
                <input
                    type="text"
                    placeholder="Логин"
                    value={login_}
                    onChange={e => setLogin(e.target.value)}
                />
                <input
                    type="password"
                    placeholder="Пароль"
                    value={password}
                    onChange={e => setPassword(e.target.value)}
                />
                <button type="submit">Войти</button>
            </form>
            {error && <div>{error}</div>}
        </div>
    );
}
