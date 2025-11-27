import { createApi } from './api';

const api = createApi();

export const getSubjects = async (params = {}) => {
    try {
        const response = await api.get('/subjects', { params });
        return response.data;
    } catch (err) {
        console.error('Ошибка при получении списка предметов:', err.message);
        throw new Error('Не удалось загрузить список предметов');
    }
};

export const getSubjectById = async (id) => {
    try {
        const response = await api.get(`/subjects/${id}`);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при получении предмета ${id}:`, err.message);
        throw new Error('Не удалось загрузить предмет');
    }
};

export const createSubject = async (subjectData) => {
    try {
        const response = await api.post('/subjects', subjectData);
        return response.data;
    } catch (err) {
        console.error('Ошибка при создании предмета:', err.message);
        throw new Error('Не удалось создать предмет');
    }
};

export const updateSubject = async (id, subjectData) => {
    try {
        await api.put(`/subjects/${id}`, subjectData);
        return true;
    } catch (err) {
        console.error('Ошибка при обновлении предмета:', err.message);
        throw new Error('Не удалось обновить предмет');
    }
};

export const deleteSubject = async (id, cascade = 'no') => {
    try {
        await api.delete(`/subjects/${id}?cascade=${cascade}`);
        return true;
    } catch (err) {
        console.error(`Ошибка при удалении предмета ${id}:`, err.message);
        throw new Error('Не удалось удалить предмет');
    }
};

