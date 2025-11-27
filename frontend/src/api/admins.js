import { createApi } from './api';
import { createUser, updateUser, deleteUser, getUserById, getUsers } from './users';

const api = createApi();


export const getAdmins = async (params = {}) => {
    return await getUsers({ ...params, role: 'admin' });
};


export const getAdminById = async (id) => {
    const user = await getUserById(id);
    try {
        const res = await api.get(`/admins/${id}/data`);
        return { ...user, ...res.data };
    } catch (err) {
        console.error(`Ошибка при получении admin_data для пользователя ${id}:`, err.message);
        return user;
    }
};


export const getAdminDataById = async (id) => {
    try {
        const response = await api.get(`/admins/${id}/data`);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при получении admin_data для пользователя ${id}:`, err.message);
        throw new Error('Не удалось загрузить данные администратора');
    }
};


export const createAdmin = async (adminData) => {
    try {
        const user = await createUser(adminData);
        const data = { position: adminData.position };
        await api.post(`/admins/${user.id}/data`, data);
        return { ...user, ...data };
    } catch (err) {
        console.error('Ошибка при создании администратора:', err.message);
        throw new Error('Не удалось создать администратора');
    }
};


export const updateAdmin = async (id, adminData) => {
    try {
        await updateUser(id, adminData);
        await api.put(`/admins/${id}/data`, { position: adminData.position });
    } catch (err) {
        console.error(`Ошибка при обновлении администратора ${id}:`, err.message);
        throw new Error('Не удалось обновить администратора');
    }
};


export const deleteAdmin = async (id, cascade = 'no') => {
    try {
        await api.delete(`/admins/${id}/data`);
        await deleteUser(id, cascade);
    } catch (err) {
        console.error(`Ошибка при удалении администратора ${id}:`, err.message);
        throw new Error('Не удалось удалить администратора');
    }
};
