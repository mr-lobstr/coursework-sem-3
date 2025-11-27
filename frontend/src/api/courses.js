import { createApi } from './api';

const api = createApi();


export const getCourses = async (params = {}) => {
    try {
        const response = await api.get('/courses', { params });
        return response.data;
    } catch (err) {
        console.error('Ошибка при получении списка курсов:', err.message);
        throw new Error('Не удалось загрузить список курсов');
    }
};

export const getCourseById = async (id) => {
    try {
        const response = await api.get(`/courses/${id}`);
        return response.data;
    } catch (err) {
        console.error('Ошибка при получении курса:', err.message);
        throw new Error('Не удалось загрузить данные курса');
    }
};

export const createCourse = async (data) => {
    try {
        const response = await api.post('/courses', data);
        return response.data;
    } catch (err) {
        console.error('Ошибка при создании курса:', err.message);
        throw new Error('Не удалось создать курс');
    }
};

export const updateCourse = async (id, data) => {
    try {
        const response = await api.put(`/courses/${id}`, data);
        return response.data;
    } catch (err) {
        console.error('Ошибка при обновлении курса:', err.message);
        throw new Error('Не удалось обновить курс');
    }
};

export const deleteCourse = async (id, cascade) => {
    try {
        const response = await api.delete(`/courses/${id}?cascade=${cascade}`);
        return response.data;
    } catch (err) {
        console.error('Ошибка при удалении курса:', err.message);
        throw new Error('Не удалось удалить курс');
    }
};


export const addTeacherToCourse = async (courseId, teacherId) => {
    try {
        const response = await api.post(`/courses/${courseId}/teachers/${teacherId}`);
        return response.data;
    } catch (err) {
        console.error('Ошибка при добавлении преподавателя в курс:', err.message);
        throw new Error('Не удалось добавить преподавателя');
    }
};

export const removeTeacherFromCourse = async (courseId, teacherId) => {
    try {
        const response = await api.delete(`/courses/${courseId}/teachers/${teacherId}`);
        return response.data;
    } catch (err) {
        console.error('Ошибка при удалении преподавателя из курса:', err.message);
        throw new Error('Не удалось удалить преподавателя');
    }
};

export const getCourseTeachers = async (courseId) => {
    try {
        const response = await api.get(`/courses/${courseId}/teachers`);
        return response.data;
    } catch (err) {
        console.error('Ошибка при загрузке преподавателей курса:', err.message);
        throw new Error('Не удалось загрузить список преподавателей');
    }
};


export const addGroupToCourse = async (courseId, groupId) => {
    try {
        const response = await api.post(`/courses/${courseId}/groups/${groupId}`);
        return response.data;
    } catch (err) {
        console.error('Ошибка при добавлении группы в курс:', err.message);
        throw new Error('Не удалось добавить группу');
    }
};

export const removeGroupFromCourse = async (courseId, groupId) => {
    try {
        const response = await api.delete(`/courses/${courseId}/groups/${groupId}`);
        return response.data;
    } catch (err) {
        console.error('Ошибка при удалении группы из курса:', err.message);
        throw new Error('Не удалось удалить группу');
    }
};

export const getCourseGroups = async (courseId) => {
    try {
        const response = await api.get(`/courses/${courseId}/groups`);
        return response.data;
    } catch (err) {
        console.error('Ошибка при загрузке групп курса:', err.message);
        throw new Error('Не удалось загрузить список групп');
    }
};



export const getTeacherCourses = async (teacherId) => {
    try {
        const res = await api.get(`/teachers/${teacherId}/courses`);
        return res.data || [];
    } catch (err) {
        console.error('Ошибка загрузки курсов преподавателя:', err.message);
        throw new Error('Не удалось загрузить курсы');
    }
};
