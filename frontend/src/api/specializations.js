import { createApi } from './api';

const api = createApi();

export const getSpecializations = async (params = {}) => {
    try {
        const response = await api.get('/specializations', { params });
        return response.data;
    } catch (err) {
        console.error('Ошибка при получении списка направлений:', err.message);
        throw new Error('Не удалось загрузить направления');
    }
};

export const updateSpecialization = async (id, specializationData) => {
    try {
        const response = await api.put(`/specializations/${id}`, specializationData);
        return response.data;
    } catch (err) {
        console.error('Ошибка при обновлении направления:', err.message);
        throw new Error('Ошибка при попытке обновить направление');
    }
};

export const deleteSpecialization = async (id, cascade = 'no') => {
    try {
        const response = await api.delete(`/specializations/${id}?cascade=${cascade}`);
        return response.data;
    } catch (err) {
        console.error('Ошибка при удалении направления:', err.message);
        throw new Error('Не удалось удалить направление');
    }
};

export const createSpecialization = async (data) => {
    try {
        const response = await api.post('/specializations', data);
        return response.data;
    } catch (err) {
        console.error('Ошибка при создании направления:', err.message);
        throw new Error('Не удалось создать направление');
    }
};

export const getSpecializationById = async (id) => {
    try {
        const response = await api.get(`/specializations/${id}`);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при получении направления ${id}:`, err.message);
        throw new Error('Не удалось загрузить данные направления');
    }
};
