import { createApi } from './api';
import { createUser, updateUser, deleteUser, getUserById } from './user';

const api = createApi();


export const getTeacherDataById = async (userId) => {
    try {
        const response = await api.get(`/teachers/${userId}/data`);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при получении данных преподавателя ${userId}:`, err.message);
        throw new Error('Не удалось получить данные преподавателя');
    }
};


export const createTeacher = async (teacherData) => {
    try {
        const user = await createUser(teacherData);

        const teacherInfo = {
            position: teacherData.position,
            academic_degree: teacherData.academic_degree,
            academic_rank: teacherData.academic_rank,
        };

        await api.post(`/teachers/${user.id}/data`, teacherInfo);
        return user;
    } catch (err) {
        console.error('Ошибка при создании преподавателя:', err.message);
        throw new Error('Не удалось создать преподавателя');
    }
};


export const updateTeacher = async (userId, teacherData) => {
    try {
        await updateUser(userId, teacherData);

        const teacherInfo = {
            position: teacherData.position,
            academic_degree: teacherData.academic_degree,
            academic_rank: teacherData.academic_rank,
        };

        await api.put(`/teachers/${userId}/data`, teacherInfo);
        return true;
    } catch (err) {
        console.error(`Ошибка при обновлении преподавателя ${userId}:`, err.message);
        throw new Error('Не удалось обновить данные преподавателя');
    }
};


export const deleteTeacher = async (userId, cascade = 'no') => {
    try {
        await api.delete(`/teachers/${userId}/data`);
        await deleteUser(userId, cascade);
        return true;
    } catch (err) {
        console.error(`Ошибка при удалении преподавателя ${userId}:`, err.message);
        throw new Error('Не удалось удалить преподавателя');
    }
};


export const getTeacherById = async (userId) => {
    try {
        const user = await getUserById(userId);
        const data = await getTeacherDataById(userId);
        return { ...user, ...data };
    } catch (err) {
        console.error(`Ошибка при получении преподавателя ${userId}:`, err.message);
        throw new Error('Не удалось загрузить данные преподавателя');
    }
};
