import { useEffect, useState } from 'react';
import { useAuth } from '../context/AuthContext';
import { useNavigate } from 'react-router-dom';
import { getRoles } from '../api/user';
import '../components-styles/profilePanel.css';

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
                const map = { admin: 'Администратор', teacher: 'Преподаватель', student: 'Студент' };
                const translated = map[found.name] || '';
                setRoleLabel(translated);
            } catch (e) {
                setError(e.message);
            }
        };
        loadRole();
    }, [user, setError]);

    const handleCopyLogin = () => {
        navigator.clipboard.writeText(user.login);
    };

    return (
        <div className="profile-overlay" onClick={onClose}>
            <div className="profile-panel" onClick={e => e.stopPropagation()}>
                <button className="profile-close" onClick={onClose}>×</button>
                <div className="profile-name">{`${user.surname} ${user.name} ${user.middle_name}`}</div>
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
                        onClick={() => navigate('/password-change')}
                    >
                        Сменить пароль
                    </button>
                </div>
            </div>
        </div>
    );
}
