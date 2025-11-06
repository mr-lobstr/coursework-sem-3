import { useState } from 'react';
import { useAuth } from '../context/AuthContext';
import { useNavigate } from 'react-router-dom';
import ProfilePanel from './profilePanel';
import '../components-styles/header.css';

export default function Header() {
    const { user, error, logout } = useAuth();
    const navigate = useNavigate();
    const [showProfile, setShowProfile] = useState(false);

    const handleLogout = () => {
        logout();
        navigate('/login');
    };

    const formatName = user
        ? `${user.surname} ${user.name[0]}. ${user.middle_name[0]}.`
        : '';

    return (
        <>
            <header className="header">
                <div className="header-left">
                    <div className="header-logo"></div>
                    <span className="header-title">Система тестирования</span>
                </div>
                <div className="header-right">
                    <span
                        className="header-user"
                        onClick={() => setShowProfile(true)}
                    >
                        {formatName}
                    </span>
                    <button className="header-logout" onClick={handleLogout}>
                        Выход
                    </button>
                </div>
            </header>
            {error && <div className="header-error">{error}</div>}
            {showProfile && <ProfilePanel onClose={() => setShowProfile(false)} />}
        </>
    );
}
