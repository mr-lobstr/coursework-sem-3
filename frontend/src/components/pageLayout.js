// components/pageLayout.js

import { useState } from "react";
import { useAuth } from "../context/auth";
import { useNavigate, Outlet } from "react-router-dom";

import ProfilePanel from "../panels/profile";
import ErrorMessage from "../components/errorMessage";

import "../components-styles/pageLayout.css";

export default function PageLayout() {
    const { user, error, setError } = useAuth();
    const [showProfile, setShowProfile] = useState(false);

    return (
        <>
            <PageHeader onProfile={() => setShowProfile(true)} />

            <div className="page-background">
                <div className="page-container">
                    <Outlet />
                </div>
            </div>

            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}

            {showProfile && user && (
                <ProfilePanel onClose={() => setShowProfile(false)} />
            )}
        </>
    );
}

function PageHeader({ onProfile }) {
    const { user, logout } = useAuth();
    const navigate = useNavigate();

    const handleLogout = () => {
        logout();
        navigate("/login", { replace: true });
    };

    const formatName = user
        ? `${user.surname} ${user.name[0]}. ${user.middle_name ? user.middle_name[0] + "." : ""}`
        : "";

    return (
        <header className="header">
            <div className="header-left">
                <div className="header-logo"></div>
                <span className="header-title">Система тестирования</span>
            </div>

            {user && (
                <div className="header-right">
                    <span className="header-user" onClick={onProfile}>
                        {formatName}
                    </span>

                    <button className="header-logout" onClick={handleLogout}>
                        Выход
                    </button>
                </div>
            )}
        </header>
    );
}