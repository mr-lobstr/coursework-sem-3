import React, { useEffect } from 'react';
import { BrowserRouter as Router, Routes, Route, useNavigate, useLocation } from 'react-router-dom';
import { AuthProvider, useAuth } from './context/auth';
import { AccessProvider, useAccess } from './context/access';

import Login from './pages/login';
import PasswordChange from './pages/passwordChange';
import ErrorMessage from './components/errorMessage';
import PageLayout from './components/pageLayout';
import RoleGuard from './components/roleGuard';

import AdminPage from './pages/adminPage';
import TeacherPage from './pages/teacherPage';
import CoursePage from './pages/coursePage';
import TestPage from './pages/testPage';
import StudentPage from './pages/studentPage';
import TestRunPage from './pages/testRunPage';

function App() {
    return (
        <Router>
            <AuthProvider>
                <AccessProvider>
                    <AppRoutes />
                </AccessProvider>
            </AuthProvider>
        </Router>
    );
}

function AppRoutes() {
    const navigate = useNavigate();
    const location = useLocation();
    const { user } = useAuth();
    const { roles } = useAccess();

    useEffect(() => {
        if (user && user.password_status !== 'set_user') {
            navigate('/password-change', { replace: true });
        }
    }, [user, navigate]);

    return (
        <Routes>
            <Route path="/login" element={<Login />} />
            <Route path="/password-change" element={<PasswordChange />} />
            <Route element={<PageLayout />}>
                <Route path="/" element={<HomeRedirect />} />

                <Route
                    path="*"
                    element={
                        <ErrorMessage
                            message={`Страница "${location.pathname}" не найдена. Проверьте URL.`}
                            onClose={() => { navigate('/'); }}
                        />
                    }
                />

                <Route
                    path="/admin-page/*"
                    element={
                        <RoleGuard allowedRoles={[roles?.admin]}>
                            <AdminPage />
                        </RoleGuard>
                    }
                />

                <Route
                    path="/admin-page/students/:groupId?"
                    element={
                        <RoleGuard allowedRoles={[roles?.admin]}>
                            <AdminPage />
                        </RoleGuard>
                    }
                />

                <Route
                    path="/teacher-page/courses"
                    element={
                        <RoleGuard allowedRoles={[roles?.teacher]}>
                            <TeacherPage />
                        </RoleGuard>
                    }
                />

                <Route
                    path="/teacher-page/courses/:id"
                    element={
                        <RoleGuard allowedRoles={[roles?.teacher, roles?.student]}>
                            <CoursePage />
                        </RoleGuard>
                    }
                />

                <Route
                    path="/teacher-page/courses/:course_id/tests/:test_id"
                    element={
                        <RoleGuard allowedRoles={[roles?.teacher, roles?.student]}>
                            <TestPage />
                        </RoleGuard>
                    }
                />

                <Route
                    path="/student-page"
                    element={
                        <RoleGuard allowedRoles={[roles?.student]}>
                            <StudentPage />
                        </RoleGuard>
                    }
                />

                <Route
                    path="/teacher-page/courses/:course_id/tests/:test_id/run"
                    element={
                        <RoleGuard allowedRoles={[roles?.student]}>
                            <TestRunPage />
                        </RoleGuard>
                    }
                />
            </Route>
        </Routes>
    );
}

function HomeRedirect() {
    const { user } = useAuth();
    const { roles } = useAccess();
    const navigate = useNavigate();

    useEffect(() => {
        if (!user || !roles) {
            navigate('/login');
            return;
        }

        if (user.role_id === roles.admin?.id) {
            navigate('/admin-page');
        } else if (user.role_id === roles.teacher?.id) {
            navigate('/teacher-page/courses');
        } else if (user.role_id === roles.student?.id) {
            navigate('/student-page');
        } else {
            navigate('/login');
        }
    }, [user, roles, navigate]);

    return null;
}

export default App;
