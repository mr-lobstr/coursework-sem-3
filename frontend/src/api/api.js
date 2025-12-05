import axios from 'axios';

export const createApi = () => {
    const api = axios.create({
        baseURL: "http://localhost:10000",
        headers: {
            'Content-Type': 'application/json'
        },
        withCredentials: true 
    });

    api.interceptors.response.use(
        response => {
            return response;
        },
        error => {
            const status = error.response?.status;
            const data = error.response?.data;
            const err = data?.err || (
                status === 0 ? 'Сервер недоступен' : 'Ошибка соединения с сервером'
            );

            throw new Error(err);
        }
    );

    return api;
};
