import { createUser, updateUser, deleteUser } from './users';
import { createApi } from './api';

const api = createApi();


export const getStudentDataById = async (userId) => {
    try {
        const response = await api.get(`/students/${userId}/data`);
        return response.data;
    } catch (err) {
        console.error(`Ошибка при получении данных студента ${userId}:`, err.message);
        throw new Error('Не удалось загрузить данные студента');
    }
};


export const createStudent = async (studentData) => {
    try {
        const user = await createUser(studentData);

        await api.post(`/students/${user.id}/data`, {
            group_id: studentData.group_id,
            enrollment_date: studentData.enrollment_date,
            education_form: studentData.education_form,
        });

        return user;
    } catch (err) {
        console.error('Ошибка при создании студента:', err.message);
        throw new Error('Не удалось создать студента');
    }
};


export const updateStudent = async (userId, studentData) => {
    try {
        await updateUser(userId, studentData);

        await api.put(`/students/${userId}/data`, {
            group_id: studentData.group_id,
            enrollment_date: studentData.enrollment_date,
            education_form: studentData.education_form,
        });
    } catch (err) {
        console.error(`Ошибка при обновлении студента ${userId}:`, err.message);
        throw new Error('Не удалось обновить данные студента');
    }
};


export const deleteStudent = async (userId, cascade = 'no') => {
    try {
        await api.delete(`/students/${userId}/data`);
        await deleteUser(userId, cascade);
    } catch (err) {
        console.error(`Ошибка при удалении студента ${userId}:`, err.message);
        throw new Error('Не удалось удалить студента');
    }
};


export const getStudents = async (params = {}) => {
    try {
        const response = await api.get('/users', {
            params: { ...params, role: 'student' },
        });
        return response.data;
    } catch (err) {
        console.error('Ошибка при загрузке списка студентов:', err.message);
        throw new Error('Не удалось загрузить студентов');
    }
};



export const getStudentCurrentSemester = async () => {
    try {
        const response = await api.get('/students/current_semester');
        return response.data;
    } catch (err) {
        console.error('Ошибка при получении текущего семестра студента:', err.message);
        throw new Error('Не удалось получить текущий семестр студента');
    }
};

export const getStudentCoursesBySemester = async (semester_number) => {
    try {
        const response = await api.get(`/students/courses/${semester_number}`);
        return response.data;
    } catch (err) {
        console.error(
            `Ошибка при получении курсов студента за семестр ${semester_number}:`,
            err.message
        );
        throw new Error('Не удалось загрузить курсы студента');
    }
};


export const getStudentTestAttempts = async (testId, studentId) => {
    try {
        const response = await api.get(`/tests/${testId}/students/${studentId}/attempts_count`);
        return response.data;
    } catch (err) {
        console.error(
            `Ошибка получения попыток студента ${studentId} по тесту ${testId}:`,
            err.message
        );
        throw new Error("Не удалось загрузить информацию о попытках студента");
    }
};