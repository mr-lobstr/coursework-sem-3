import { createApi } from './api';

const api = createApi();

export const getFaculties = async (params = {}) => {
    try {
        const response = await api.get('/faculties', { params });
        return response.data;
    } catch (err) {
        console.error('Ошибка при получении списка факультетов:', err.message);
        throw new Error('Не удалось загрузить факультеты');
    }
};

export const getFacultyById = async (id) => {
    try {
        const response = await api.get(`/faculties/${id}`);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при получении факультета ${id}:`, err.message);
        throw new Error('Не удалось загрузить данные факультета');
    }
};

export const updateFaculty = async (facultyId, facultyData) => {
    try {
        const response = await api.put(`/faculties/${facultyId}`, facultyData);
        return response.data;
    } catch (err) {
        console.error('Ошибка при обновлении факультета:', err.message);
        throw new Error('Ошибка при попытке обновить факультет');
    }
};

export const deleteFaculty = async (facultyId, cascade = 'no') => {
    try {
        const response = await api.delete(`/faculties/${facultyId}`, {
            params: { cascade }
        });
        return response.data;
    } catch (err) {
        console.error('Ошибка при удалении факультета:', err.message);
        throw new Error('Ошибка при удалении факультета');
    }
};

export const createFaculty = async (facultyData) => {
    try {
        const response = await api.post('/faculties', facultyData);
        return response.data;
    } catch (err) {
        console.error('Ошибка при создании факультета:', err.message);
        throw new Error('Не удалось создать факультет');
    }
};