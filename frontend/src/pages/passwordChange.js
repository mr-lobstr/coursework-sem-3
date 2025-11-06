import { useState } from 'react';
import { useNavigate } from 'react-router-dom';
import { useAuth } from '../context/AuthContext';
import { changePassword } from '../api/user';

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
            setError(err.message);
        }
    };

    return (
        <div>
            <h2>Смена пароля</h2>
            <form onSubmit={handleSubmit}>
                <input
                    type="password"
                    placeholder="Новый пароль"
                    value={password1}
                    onChange={e => setPassword1(e.target.value)}
                />
                <input
                    type="password"
                    placeholder="Повторите пароль"
                    value={password2}
                    onChange={e => setPassword2(e.target.value)}
                />
                <button type="submit">Изменить пароль</button>
            </form>
            {error && <div>{error}</div>}
        </div>
    );
}
