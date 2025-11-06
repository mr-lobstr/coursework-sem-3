import { BrowserRouter as Router, Routes, Route, Navigate, useLocation } from 'react-router-dom';
import { AuthProvider, useAuth } from './context/AuthContext';

import Login from './pages/login';
import Profile from './pages/profile';
import PasswordChange from './pages/passwordChange';
import Home from './pages/home';

function PrivateRoute({ children }) {
    const { user } = useAuth();
    const location = useLocation();

    if (!user) return <Navigate to="/login" />;
    if (user.password_status !== 'set_user' && location.pathname !== '/password-change') {
        return <Navigate to="/password-change" />;
    }

    return children;
}

export default function App() {
    return (
        <AuthProvider>
            <Router>
                <Routes>
                    <Route
                        path="/profile"
                        element={
                            <PrivateRoute>
                               <Profile />
                            </PrivateRoute>
                        }
                    />
                    <Route path="/login" element={<Login />} />
                    <Route
                        path="/password-change"
                        element={
                            <PrivateRoute>
                                <PasswordChange />
                            </PrivateRoute>
                        }
                    />
                    <Route
                        path="/"
                        element={
                            <PrivateRoute>
                                <Home />
                            </PrivateRoute>
                        }
                    />
                    <Route path="*" element={<Navigate to="/login" replace />} />
                </Routes>
            </Router>
        </AuthProvider>
    );
}
