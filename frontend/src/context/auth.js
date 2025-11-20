import { createContext, useState, useEffect, useContext } from 'react';
import { loginApi, refreshApi } from '../api/auth';
import Loading from '../components/loading';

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

    useEffect(() => {
        const initialise = async () => {
            if (user) {
                try {
                    const data = await refreshApi();
                    if (data) {
                        setUser(data);
                        localStorage.setItem('user', JSON.stringify(data));
                        setError(null);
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

        const interval = setInterval(async () => {
            try {
                const data = await refreshApi();
                if (data) {
                    setUser(data);
                    localStorage.setItem('user', JSON.stringify(data));
                    setError(null);
                } else {
                    setUser(null);
                    localStorage.removeItem('user');
                }
            } catch (err) {
                setUser(null);
                localStorage.removeItem('user');
                setError(err.message || 'Ошибка обновления данных');
            }
        }, ACCESS_TOKEN_TIME - 1000);

        return () => clearInterval(interval);
    }, [user]);

    const login = async (login_, password) => {
        try {
            const data = await loginApi(login_, password);
            setUser(data);
            localStorage.setItem('user', JSON.stringify(data));
            setError(null);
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
    };

    const value = {
        user,
        login,
        logout,
        loading,
        error,
        setError
    };

    return (
        <AuthContext.Provider value={value}>
            {!loading ? children : <Loading />}
        </AuthContext.Provider>
    );
};

export const useAuth = () => useContext(AuthContext);
