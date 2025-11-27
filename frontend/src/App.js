import React from 'react';
import { BrowserRouter as Router } from 'react-router-dom';
import { AuthProvider } from './context/auth';
import { AccessProvider } from './context/access';
import AppRoutes from './appRoutes';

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

export default App;
