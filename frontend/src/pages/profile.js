import { useEffect, useState } from 'react';
import { useAuth } from '../context/AuthContext';
import { getRoles } from '../api/user';
import Header from '../components/header';

export default function Profile() {
    const { user, setError } = useAuth();
    const [roleName, setRoleName] = useState('');

    useEffect(() => {
        const fetchRole = async () => {
            try {
                const roles = await getRoles();
                const found = roles.find(r => r.id === user.role_id);
                if (found) setRoleName(found.name);
            } catch (err) {
                setError(err.message);
            }
        };
        fetchRole();
    }, [user, setError]);

    return (
        <div style={{ paddingTop: '60px' }}>
            <Header />
            <div style={{ padding: '20px' }}>
                <h2>Профиль пользователя</h2>
                <div style={{ marginTop: '20px' }}>
                    <p><strong>Фамилия:</strong> {user.surname}</p>
                    <p><strong>Имя:</strong> {user.name}</p>
                    <p><strong>Отчество:</strong> {user.middle_name}</p>
                    <p><strong>Логин:</strong> {user.login}</p>
                    {roleName && <p><strong>Роль:</strong> {roleName}</p>}
                </div>
            </div>
        </div>
    );
}
