import { BrowserRouter as Router, Routes, Route, Navigate, useLocation } from 'react-router-dom';
import { AuthProvider, useAuth } from './context/AuthContext';
import { LayoutProvider } from './context/LayoutContext';

import Login from './pages/login';
import Profile from './pages/profile';
import PasswordChange from './pages/passwordChange';
import Home from './pages/home';
import Sidebar from './components/sidebar';
import Specializations from './pages/specializations';
import Groups from './pages/groups';
import GroupStudentsPage from './pages/groupStudents';
import Admins from './pages/admins';
import Subjects from './pages/subjects';
import Teachers from './pages/teachers';
import Courses from './pages/courses';
import CoursePage from './pages/coursePage';
import TestPage from './pages/testPage';



function PrivateRoute({ children }) {
    const { user } = useAuth();
    const location = useLocation();

    if (!user) return <Navigate to="/login" />;
    if (user.password_status !== 'set_user' && location.pathname !== '/password-change') {
        return <Navigate to="/password-change" />;
    }

    return children;
}

function AppContent() {
    const location = useLocation();
    const hideSidebar =
        location.pathname === '/login' || location.pathname === '/password-change';

    return (
        <>
            {!hideSidebar && <Sidebar />}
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
                    path="/specializations"
                    element={
                        <PrivateRoute>
                            <Specializations />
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
                <Route
                    path="/faculties"
                    element={
                        <PrivateRoute>
                            <Home />
                        </PrivateRoute>
                    }
                />
                <Route
                    path="/groups"
                    element={
                        <PrivateRoute>
                            <Groups />
                        </PrivateRoute>
                    }
                />
                <Route
                    path="/admins"
                    element={
                        <PrivateRoute>
                            <Admins />
                        </PrivateRoute>
                    }
                />
                <Route
                    path="/subjects"
                    element={
                        <PrivateRoute>
                            <Subjects />
                        </PrivateRoute>
                    }
                />
                <Route
                    path="/groups/:id/students"
                    element={
                        <PrivateRoute>
                            <GroupStudentsPage readOnly />
                        </PrivateRoute>
                    }
                />
                <Route
                    path="/teachers"
                    element={
                        <PrivateRoute>
                            <Teachers />
                        </PrivateRoute>
                    }
                />
                <Route
                    path="/courses"
                    element={
                        <PrivateRoute>
                            <Courses />
                        </PrivateRoute>
                    }
                />
                <Route
                    path="/courses/:id"
                    element={
                        <PrivateRoute>
                            <CoursePage />
                        </PrivateRoute>
                    }
                />
                <Route
                    path="/tests/:id"
                    element={
                        <PrivateRoute>
                            <TestPage />
                        </PrivateRoute>
                    }
                />


                <Route path="*" element={<Navigate to="/login" replace />} />
            </Routes>
        </>
    );
}

export default function App() {
    return (
        <AuthProvider>
            <LayoutProvider>
                <Router>
                    <AppContent />
                </Router>
            </LayoutProvider>
        </AuthProvider>
    );
}
