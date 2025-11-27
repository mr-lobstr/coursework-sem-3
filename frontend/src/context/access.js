import React, { createContext, useContext, useEffect, useState } from 'react';
import { useAuth } from './auth';
import { getRoles } from '../api/users';

const AccessContext = createContext();

export const AccessProvider = ({ children }) => {
    const { user, setError } = useAuth();
    const [roles, setRoles] = useState(null);


    useEffect(() => {
        const loadRoles = async () => {
            try {
                if (!user) return;

                const data = await getRoles();

                const mapped = {};
                data.forEach(role => {
                    mapped[role.name] = { id: role.id, name: role.name };
                });

                setRoles(mapped);
            } catch (err) {
                setError(err.message || 'Ошибка загрузки ролей');
            }
        };

        loadRoles();
    }, [user, setError]);

    const userRole = () => {
        if (!roles || !user) return null;
        return Object.values(roles).find(r => r.id === user.role_id) || null;
    };

    const userRoleIs = (roleObject) => {
        if (!roles || !user || !roleObject) return false;
        return user.role_id === roleObject.id;
    };

    const value = {
        roles,
        userRole: userRole(),
        userRoleIs
    };

    return (
        <AccessContext.Provider value={value}>
            {children}
        </AccessContext.Provider>
    );
};

export const useAccess = () => useContext(AccessContext);
