import { createApi } from './api';

const api = createApi();

export const getRoles = async () => {
    try {
        const response = await api.get('/roles');
        return response.data;
    } catch (err) {
        console.log('Ошибка получения списка ролей:', err.message);
        throw new Error('Не удалось загрузить список ролей');
    }
};


export const changePassword = async (userId, userData) => {
    try {
        const response = await api.patch(`/password`, userData);
        return response.data;
    } catch {
        throw new Error('Не удалось изменить пароль');
    }
};


export const resetUserPassword = async (userId) => {
    try {
        await api.delete(`/users/${userId}/password`);
        return true;
    } catch (err) {
        console.error(`Ошибка при сбросе пароля пользователя ${userId}:`, err.message);
        throw new Error('Не удалось сбросить пароль пользователя');
    }
};


export const getUsers = async (params = {}) => {
    try {
        const response = await api.get('/users', { params });
        return response.data;
    } catch (err) {
        console.error('Ошибка при получении пользователей:', err.message);
        throw new Error('Не удалось загрузить пользователей');
    }
};


export const getUserById = async (id) => {
    try {
        const response = await api.get(`/users/${id}`);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при получении пользователя ${id}:`, err.message);
        throw new Error('Не удалось загрузить данные пользователя');
    }
};


export const createUser = async (userData) => {
    try {
        const response = await api.post('/users', userData);
        return response.data;
    } catch (err) {
        console.error('Ошибка при создании пользователя:', err.message);
        throw new Error('Не удалось создать пользователя');
    }
};


export const updateUser = async (id, userData) => {
    try {
        const response = await api.put(`/users/${id}`, userData);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при обновлении пользователя ${id}:`, err.message);
        throw new Error('Не удалось обновить данные пользователя');
    }
};


export const deleteUser = async (id, cascade = 'no') => {
    try {
        const response = await api.delete(`/users/${id}`, { params: { cascade } });
        return response.data;
    } catch (err) {
        console.error(`Ошибка при удалении пользователя ${id}:`, err.message);
        throw new Error('Не удалось удалить пользователя');
    }
};