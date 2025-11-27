import React from 'react';
import { useAccess } from '../context/access';
import { useNavigate } from 'react-router-dom';
import ErrorMessage from './errorMessage';

export default function RoleGuard({ allowedRoles = [], children }) {
    const { roles, userRoleIs } = useAccess();
    const navigate = useNavigate();

    if (!roles) {
        return null;
    }

    if (!allowedRoles || allowedRoles.length === 0) {
        return children;
    }

    const isAllowed = allowedRoles.some((roleObj) => {
        if (!roleObj) return false;
        return userRoleIs(roleObj);
    });

    if (!isAllowed) {
        return (
            <ErrorMessage
                message="У вас нет доступа к этой странице"
                onClose={() => { navigate('/login'); }}
            />
        );
    }

    return children;
}
