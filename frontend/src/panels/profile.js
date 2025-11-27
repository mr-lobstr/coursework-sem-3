import { useEffect, useState } from 'react';
import { useAuth } from '../context/auth';
import { useNavigate } from 'react-router-dom';
import { getRoles } from '../api/users';

import '../panels-styles/profile.css';

export default function ProfilePanel({ onClose }) {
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

        if (user) {
            loadRole();
        }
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
                <button className="profile-close" onClick={onClose} aria-label="Закрыть">
                    ×
                </button>
    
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
