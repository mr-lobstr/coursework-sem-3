import { createApi } from './api';

const api = createApi();


export const getAnswerResults = async (courseId, testId, attemptId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/attempts/${attemptId}/answer_results`
        );
        return res.data;
    } catch (err) {
        console.error('Ошибка получения answer_results:', err.message);
        throw new Error('Не удалось загрузить результаты ответов');
    }
};


export const getStudentResults = async (courseId, testId, studentId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/students/${studentId}/results`
        );
        return res.data;
    } catch (err) {
        console.error('Ошибка получения student_results:', err.message);
        throw new Error('Не удалось загрузить результаты студента');
    }
};


export const getGroupResults = async (courseId, testId, groupId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/groups/${groupId}/results`
        );
        return res.data;
    } catch (err) {
        console.error('Ошибка получения group_results:', err.message);
        throw new Error('Не удалось загрузить результаты группы');
    }
};


export const getGroupAvgResults = async (courseId, testId, groupId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/groups/${groupId}/avg_results`
        );
        return res.data;
    } catch (err) {
        console.error('Ошибка получения group_avg_results:', err.message);
        throw new Error('Не удалось загрузить средние результаты группы');
    }
};


export const getTestAvgResults = async (courseId, testId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/avg_results`
        );
        return res.data;
    } catch (err) {
        console.error('Ошибка получения test_avg_results:', err.message);
        throw new Error('Не удалось загрузить средние результаты теста');
    }
};


export const getTestAvgTime = async (courseId, testId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/avg_time`
        );
        return res.data;
    } catch (err) {
        console.error('Ошибка получения test_avg_time:', err.message);
        throw new Error('Не удалось загрузить среднее время выполнения');
    }
};


export const getGroupAvgTime = async (courseId, testId, groupId) => {
    try {
        const res = await api.get(
            `/courses/${courseId}/tests/${testId}/groups/${groupId}/avg_time`
        );
        return res.data;
    } catch (err) {
        console.error('Ошибка получения group_avg_time:', err.message);
        throw new Error('Не удалось загрузить среднее время группы');
    }
};
