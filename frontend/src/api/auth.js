import { createApi } from '../api/api';

const api = createApi();

export const loginApi = async (login, password) => {
    try {
        const response = await api.post('/login', {}, {
            headers: {
                'X-User-Login': login,
                'X-User-Password': password
            }
        });

        console.log('Авторизация прошла успешно');
        return response.data;
    } catch (err) {
        console.log('Ошибка авторизации:', err.message);
        throw new Error('Неверный логин или пароль');
    }
};

export const refreshApi = async () => {
    try {
        const response = await api.post('/refresh');
        return response.data;
    } catch (err){
        console.log('Ошибка обновления access токена:', err.message);
        throw new Error('Не удалось обновить access токен');
    }
};
