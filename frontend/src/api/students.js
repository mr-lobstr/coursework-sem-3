import { createUser, updateUser, deleteUser, getUserById } from './user';
import { createApi } from './api';

const api = createApi();

export const getStudentDataById = async (userId) => {
    const response = await api.get(`/students/${userId}/data`);
    return response.data;
};

export const createStudent = async (studentData) => {
    const user = await createUser(studentData);
    await api.post(`/students/${user.id}/data`, {
        group_id: studentData.group_id,
        enrollment_date: studentData.enrollment_date,
        education_form: studentData.education_form,
    });
    return user;
};

export const updateStudent = async (userId, studentData) => {
    await updateUser(userId, studentData);
    await api.put(`/students/${userId}/data`, {
        group_id: studentData.group_id,
        enrollment_date: studentData.enrollment_date,
        education_form: studentData.education_form,
    });
};

export const deleteStudent = async (userId, cascade = 'no') => {
    await api.delete(`/students/${userId}/data`);
    await deleteUser(userId, cascade);
};

export const getStudents = async (params = {}) => {
    return await api.get('/users', { params: { ...params, role: 'student' } })
        .then(res => res.data);
};
