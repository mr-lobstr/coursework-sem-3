import { createApi } from './api';

const api = createApi();

export const getTestsByCourse = async (courseId) => {
    try {
        const response = await api.get(`/courses/${courseId}/tests`);
        return response.data;
    } catch (err) {
        console.error('Ошибка получения тестов курса:', err.message);
        throw new Error('Не удалось загрузить тесты курса');
    }
};

export const getTestById = async (testId) => {
    try {
        const response = await api.get(`/tests/${testId}`);
        return response.data;
    } catch (err) {
        console.error('Ошибка получения теста:', err.message);
        throw new Error('Не удалось загрузить данные теста');
    }
};

export const createTest = async (courseId, data) => {
    try {
        const response = await api.post(`/courses/${courseId}/tests`, data);
        return response.data;
    } catch (err) {
        console.error('Ошибка создания теста:', err.message);
        throw new Error('Не удалось создать тест');
    }
};


export const updateTest = async (courseId, testId, data) => {
    try {
        const response = await api.put(`/courses/${courseId}/tests/${testId}`, data);
        return response.data;
    } catch (err) {
        console.error('Ошибка обновления теста:', err.message);
        throw new Error('Не удалось обновить тест');
    }
};

export const deleteTest = async (courseId, testId, cascade) => {
    try {
        const response = await api.delete(`/courses/${courseId}/tests/${testId}?cascade=${cascade}`);
        return response.data;
    } catch (err) {
        console.error('Ошибка удаления теста:', err.message);
        throw new Error('Не удалось удалить тест');
    }
};
