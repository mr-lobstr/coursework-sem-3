import { createContext, useState, useEffect, useContext, useRef } from 'react';
import { loginApi, refreshApi } from '../api/auth';
import Loading from '../components/loading';
import ErrorMessage from '../components/errorMessage';

const ACCESS_TOKEN_TIME = 1 * 60 * 1000;

const AuthContext = createContext();

export const AuthProvider = ({ children }) => {
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);
    const [user, setUser] = useState(() => {
        try {
            const storedUser = localStorage.getItem('user');
            return storedUser ? JSON.parse(storedUser) : null;
        } catch {
            localStorage.removeItem('user');
            return null;
        }
    });

    const refreshIntervalRef = useRef(null);

    const clearRefreshTimer = () => {
        if (refreshIntervalRef.current) {
            clearInterval(refreshIntervalRef.current);
            refreshIntervalRef.current = null;
        }
    };

    const startRefreshTimer = () => {
        clearRefreshTimer();
        refreshIntervalRef.current = setInterval(async () => {
            try {
                const data = await refreshApi();
                if (data) {
                    setUser(data);
                    localStorage.setItem('user', JSON.stringify(data));
                    setError(null);
                } else {
                    setUser(null);
                    localStorage.removeItem('user');
                    clearRefreshTimer();
                }
            } catch (err) {
                setUser(null);
                localStorage.removeItem('user');
                setError(err.message || 'Ошибка обновления данных');
                clearRefreshTimer();
            }
        }, ACCESS_TOKEN_TIME - 1000);
    };

    useEffect(() => {
        const initialise = async () => {
            if (user) {
                try {
                    const data = await refreshApi();
                    if (data) {
                        setUser(data);
                        localStorage.setItem('user', JSON.stringify(data));
                        setError(null);
                        startRefreshTimer();
                    } else {
                        setUser(null);
                        localStorage.removeItem('user');
                    }
                } catch (err) {
                    setUser(null);
                    localStorage.removeItem('user');
                    setError(err.message || 'Ошибка обновления данных');
                }
            }
            setLoading(false);
        };

        initialise();

        return () => {
            clearRefreshTimer();
        };
    }, []);

    const login = async (login_, password) => {
        try {
            const data = await loginApi(login_, password);
            setUser(data);
            localStorage.setItem('user', JSON.stringify(data));
            setError(null);
            startRefreshTimer();
            return true;
        } catch (e) {
            setError(e.message || 'Ошибка входа');
            return false;
        }
    };

    const logout = () => {
        localStorage.removeItem('user');
        setUser(null);
        setError(null);
        clearRefreshTimer();
    };

    const value = {
        user,
        setUser,
        login,
        logout,
        loading,
        error,
        setError
    };

    return (
        <AuthContext.Provider value={value}>
            {loading ? <Loading /> : children}
        </AuthContext.Provider>
    );
};

export const useAuth = () => useContext(AuthContext);
