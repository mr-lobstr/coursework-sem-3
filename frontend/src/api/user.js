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
        const response = await api.patch(`/users/${userId}/password`, userData);
        return response.data;
    } catch {
        throw new Error('Не удалось изменить пароль');
    }
};
