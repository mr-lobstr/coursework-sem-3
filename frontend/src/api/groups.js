import { createApi } from './api';

const api = createApi();

export const getGroups = async (params = {}) => {
    try {
        const response = await api.get('/groups', { params });
        return response.data;
    } catch (err) {
        console.error('Ошибка при получении списка групп:', err.message);
        throw new Error('Не удалось загрузить группы');
    }
};

export const getGroupStudents = async (groupId) => {
    try {
        const response = await api.get(`/groups/${groupId}/students`);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при получении студентов группы ${groupId}:`, err.message);
        throw new Error('Не удалось загрузить список студентов');
    }
};

export const getGroupById = async (id) => {
    try {
        const response = await api.get(`/groups/${id}`);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при получении группы ${id}:`, err.message);
        throw new Error('Не удалось загрузить данные группы');
    }
};

export const createGroup = async (groupData) => {
    try {
        const response = await api.post('/groups', groupData);
        return response.data;
    } catch (err) {
        console.error('Ошибка при создании группы:', err.message);
        throw new Error('Не удалось создать группу');
    }
};

export const deleteGroup = async (groupId, cascade = 'no') => {
    try {
        await api.delete(`/groups/${groupId}?cascade=${cascade}`);
    } catch (err) {
        console.error('Ошибка при удалении группы:', err.message);
        throw new Error('Не удалось удалить группу');
    }
};

export const updateGroup = async (groupId, groupData) => {
    try {
        const response = await api.put(`/groups/${groupId}`, groupData);
        return response.data;
    } catch (err) {
        console.error('Ошибка при обновлении группы:', err.message);
        throw new Error('Не удалось обновить группу');
    }
};

